// v2.0 W5 second round, step 5.9 (2026-12-05): the names warmup animation FILES use - one table for the warmup module
// (warmup.hpp: <Character>_<Situation>.bin in t7ghost\warmup) and for add-on support (addons_core.hpp: the same file
// names inside a Warmups add-on). Pure: no game, no Windows.
#pragma once
#include <cstring>
#include <string>

namespace wnames {

struct Char { int id; const char *file; const char *label; }; // game character id, the file name's first part, F1's name
constexpr Char kChars[] = {
	{ 0, "Paul", "Paul" }, { 1, "Law", "Law" }, { 2, "King", "King" }, { 3, "Yoshimitsu", "Yoshimitsu" },
	{ 4, "Hwoarang", "Hwoarang" }, { 5, "Xiaoyu", "Xiaoyu" }, { 6, "Jin", "Jin" }, { 7, "Bryan", "Bryan" },
	{ 8, "Heihachi", "Heihachi" }, { 9, "Kazuya", "Kazuya" }, { 10, "Steve", "Steve" }, { 11, "Jack7", "Jack-7" },
	{ 12, "Asuka", "Asuka" }, { 13, "DevilJin", "Devil Jin" }, { 14, "Feng", "Feng" }, { 15, "Lili", "Lili" },
	{ 16, "Dragunov", "Dragunov" }, { 17, "Leo", "Leo" }, { 18, "Lars", "Lars" }, { 19, "Alisa", "Alisa" },
	{ 20, "Claudio", "Claudio" }, { 21, "Katarina", "Katarina" }, { 22, "LuckyChloe", "Lucky Chloe" },
	{ 23, "Shaheen", "Shaheen" }, { 24, "Josie", "Josie" }, { 25, "Gigas", "Gigas" }, { 26, "Kazumi", "Kazumi" },
	{ 28, "Nina", "Nina" }, { 29, "MasterRaven", "Master Raven" }, { 30, "Lee", "Lee" }, { 31, "Bob", "Bob" },
	{ 32, "Akuma", "Akuma" }, { 33, "Kuma", "Kuma" }, { 34, "Panda", "Panda" }, { 35, "Eddy", "Eddy" },
	{ 36, "Eliza", "Eliza" }, { 37, "Miguel", "Miguel" }, { 43, "Geese", "Geese" }, { 44, "Noctis", "Noctis" },
	{ 45, "Anna", "Anna" }, { 46, "Lei", "Lei" }, { 47, "Marduk", "Marduk" }, { 48, "ArmorKing", "Armor King" },
	{ 49, "Julia", "Julia" }, { 50, "Negan", "Negan" }, { 51, "Zafina", "Zafina" }, { 52, "Ganryu", "Ganryu" },
	{ 53, "Leroy", "Leroy" }, { 54, "Fahkumram", "Fahkumram" }, { 55, "Kunimitsu", "Kunimitsu" }, { 56, "Lidia", "Lidia" },
};

// the situations a warmup plays in (warmup.hpp's enum Sit, the same order)
constexpr int kSits = 4;
constexpr const char *kSitFiles[kSits] = { "Round1", "Up", "Down", "Final" };
constexpr const char *kSitLabels[kSits] = { "Round 1", "Up", "Down", "Final Round" };

inline const Char *by_id(int id)
{
	for (const Char &c : kChars)
		if (c.id == id)
			return &c;
	return nullptr;
}

inline bool same_nocase(const char *a, const char *b)
{
	for (;; ++a, ++b)
	{
		const char x = *a >= 'A' && *a <= 'Z' ? char(*a - 'A' + 'a') : *a, y = *b >= 'A' && *b <= 'Z' ? char(*b - 'A' + 'a') : *b;
		if (x != y)
			return false;
		if (!x)
			return true;
	}
}

// upper / lower case does not matter
inline const Char *by_file(const std::string &name)
{
	for (const Char &c : kChars)
		if (same_nocase(c.file, name.c_str()))
			return &c;
	return nullptr;
}

inline int sit_by_file(const std::string &name)
{
	for (int i = 0; i < kSits; ++i)
		if (same_nocase(kSitFiles[i], name.c_str()))
			return i;
	return -1;
}

} // namespace wnames
