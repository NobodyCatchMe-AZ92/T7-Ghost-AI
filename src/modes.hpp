// v2.0 F-MODE + F-SAVE (W1, 2026-11-22; minimal first version): which Ghost AI mode is running on top of Ghost Battle
// (the game's Treasure Battle flow), and the plain-text progress file (author: readable, editable, no protection).
//  - A mode is REQUESTED by a menu entry (offline_menu.hpp) right before the game starts Ghost Battle, and becomes
//    ACTIVE when the run starts; Ghost Battle reads the active mode's rules from here.
//  - t7ghost\progress.txt: "key=value" lines (survival_best=...). One writer (temp file + rename), tolerant reader.
#pragma once

namespace modes {

enum Mode { kGhostBattle = 0, kSurvival = 1, kTournament = 2, kTeam = 3 };
const char *const kNames[] = { "Ghost Battle", "Survival", "Ghost Tournament", "Team Battle" };

std::atomic<int> g_requested{ -1 }; // set by a menu entry, taken when the run starts
std::atomic<int> g_active{ kGhostBattle };

// v2.0 W3 Team Battle (VS CPU on the Treasure flow, like Survival): two teams of 1-8, one-round fights, the winner stays
// (health carried + 10%), a draw eliminates both. Side 0 = the player's team, 1 = the CPU's. at[] = index of the fighter
// in the ring; a team is out when at[] reaches its size. Game thread (next-fight setup, result menu).
struct Team
{
	std::vector<int> ch[2];
	std::vector<int> cos[2]; // each member's costume as picked on Character Select: the game's slot (0-3 stock, 7+ preset, 6 custom)
	std::vector<int> own[2]; // ... with slot 6: the player's custom costume slot 1-10 (0 = none)
	std::vector<char> moku[2]; // v2.0 W7 Mokujin: the member was picked on Mokujin's cell (fights as Jin, plays as Mokujin)
	int at[2] = { 0, 0 };
	int fights = 0;
	int elims[2] = { 0, 0 }; // round dots: fighters each BATTLE side (P1 / P2) knocked out before this fight (set at the fight's setup)
	int team_of[2] = { 0, 1 }; // battle side (P1 / P2) -> team (0 = the player's); set at the fight's setup
	int size_of_side(int bs) const { return int(ch[team_of[bs & 1]].size()); } // teams may differ in size (author 2026-11-29)
	// (round dots: a side shows the OTHER side's size - the fights it must win to beat that team, author 2026-11-29)
	bool over() const { return at[0] >= int(ch[0].size()) || at[1] >= int(ch[1].size()); }
	int current(int t) const { return at[t] < int(ch[t].size()) ? ch[t][at[t]] : -1; }
};
Team g_team;
std::atomic<bool> g_vs_team{ false }; // v2.0 W3 step 3d: a VS Team Battle run (VS Battle's flow, team_vs.hpp)

void request(int m)
{
	if (m == kTeam)
		g_team.at[0] = g_team.at[1] = 0, g_team.fights = 0;
	g_requested = m;
}
// a Team Battle run is starting (requested) or running - for the next-fight setup, which runs before on_next_fight()
bool team_run() { const int r = g_requested; return r == kTeam || (r < 0 && g_active == kTeam); }

// Survival run state (game thread)
int g_survival_wins = 0;

// Ghost Battle's next-fight setup calls this first: a requested mode starts here (a new run). Returns the active mode.
int on_next_fight()
{
	const int req = g_requested.exchange(-1);
	if (req >= 0)
	{
		g_active = req;
		if (req == kSurvival)
			g_survival_wins = 0;
		logf("mode: %s run starts", kNames[req]);
	}
	return g_active;
}
// rounds to win for the active mode; -1 = the mode's usual rule (Ghost Battle: Game Options)
int rounds_to_win() { return g_active == kSurvival || g_active == kTeam ? 1 : -1; }


// ---- progress file
std::mutex g_pmx;
std::map<std::string, std::string> g_progress;
bool g_progress_loaded = false;
std::wstring progress_path() { return g_dir + L"progress.txt"; }
// every gameplay line is in the file from the start, at 0 / blank (author 2026-12-25: a fresh install shows them all; players who want
// to cheat may edit them - tourney_rewards and machine_rewards drive the unlocks, unlocks.hpp). Bookkeeping lines (the special skins'
// outfit checksums, the save-copy flag, the per-character tournament counts, Mokujin's owed window, an add-on lifebar's key) still
// appear only once used. A line missing from the file is written with its default; one the mod removes shows blank.
constexpr std::pair<const char *, const char *> kDefaults[] = {
	{ "lifebar", "-1" }, { "lifebars_owned", "0" }, { "machine_owned", "" }, { "machine_rewards", "0" }, { "mokujin_unlocked", "0" },
	{ "secret_matches", "0" }, { "secret_streak", "0" }, { "secret_wins", "0" }, { "survival_best", "0" }, { "tournaments_won", "0" },
	{ "tourney_rewards", "0" },
};
void save_progress_locked();
void load_progress()
{
	std::lock_guard lk(g_pmx);
	g_progress.clear();
	std::ifstream f(progress_path());
	for (std::string line; std::getline(f, line);)
	{
		if (line.empty() || line[0] == '#' || line[0] == ';')
			continue;
		const size_t eq = line.find('=');
		if (eq == std::string::npos)
			continue;
		g_progress[line.substr(0, eq)] = line.substr(eq + 1);
	}
	g_progress_loaded = true;
	bool missing = false;
	for (const auto &[k, v] : kDefaults)
		missing = missing || !g_progress.count(k);
	if (missing)
		save_progress_locked(); // (a fresh install: the file with every line)
}
void save_progress_locked()
{
	const std::wstring tmp = progress_path() + L".tmp";
	{
		std::ofstream f(tmp, std::ios::trunc);
		f << "# T7 Single Player Expansion progress (plain text; edit at your own risk)\n";
		std::map<std::string, std::string> all = g_progress;
		for (const auto &[k, v] : kDefaults)
			all.emplace(k, v); // (not over a value the file has)
		for (const auto &[k, v] : all)
			f << k << '=' << v << '\n';
	}
	MoveFileExW(tmp.c_str(), progress_path().c_str(), MOVEFILE_REPLACE_EXISTING);
}
int get_int(const std::string &key, int def = 0)
{
	if (!g_progress_loaded)
		load_progress();
	std::lock_guard lk(g_pmx);
	const auto it = g_progress.find(key);
	return it == g_progress.end() ? def : std::atoi(it->second.c_str());
}
void set_int(const std::string &key, int v)
{
	if (!g_progress_loaded)
		load_progress();
	std::lock_guard lk(g_pmx);
	g_progress[key] = std::to_string(v);
	save_progress_locked();
}
std::string get_str(const std::string &key)
{
	if (!g_progress_loaded)
		load_progress();
	std::lock_guard lk(g_pmx);
	const auto it = g_progress.find(key);
	return it == g_progress.end() ? std::string() : it->second;
}
void set_str(const std::string &key, const std::string &v) // "" = the key is removed
{
	if (!g_progress_loaded)
		load_progress();
	std::lock_guard lk(g_pmx);
	if (v.empty())
		g_progress.erase(key);
	else
		g_progress[key] = v;
	save_progress_locked();
}
int survival_best() { return get_int("survival_best"); }
// Ghost Tournament wins (author 2026-11-24): total "tournaments_won" and per character "tournaments_won_c<id>" (the
// character of the won final; the W7 reward rules - 1st / 2nd win per character, overall wins - read them)
int tournaments_won() { return get_int("tournaments_won"); }
void add_tournament_win(int ch)
{
	if (!g_progress_loaded)
		load_progress();
	std::lock_guard lk(g_pmx);
	g_progress["tournaments_won"] = std::to_string(std::atoi(g_progress["tournaments_won"].c_str()) + 1);
	if (ch >= 0)
	{
		const std::string k = "tournaments_won_c" + std::to_string(ch);
		g_progress[k] = std::to_string(std::atoi(g_progress[k].c_str()) + 1);
	}
	save_progress_locked();
}
void reset_tournament_wins() // dev (F1 > Debug Settings)
{
	if (!g_progress_loaded)
		load_progress();
	std::lock_guard lk(g_pmx);
	for (auto it = g_progress.begin(); it != g_progress.end();)
		it = it->first.rfind("tournaments_won", 0) == 0 ? g_progress.erase(it) : std::next(it);
	save_progress_locked();
}

} // namespace modes
