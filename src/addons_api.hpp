// v2.0 W5 step 5.2 (2026-12-05): what the Ghost code (the brain loader, Ghost Battle, the Ghost Tournament) needs
// from add-on support, declared ahead of it - addons.hpp comes later in main.cpp and defines ghost_files().
//
// The author's rules (2026-12-05): a pack's Ghost data JOINS the shipped Ghosts and never replaces them; a pack's
// Ghost Players are added to the tournament list, the same character = the pack's entry while the pack is on (the
// tournament has one Ghost Player per character); stage wall maps (walls.txt) are NOT an add-on type - custom-stage
// walls will be detected automatically by a later Ghost AI task.
//
// What a Ghost Data add-on may hold (anywhere inside it):
//   *.t7p                      Ghost profiles (the file itself says its character, name and size)
//   routes_*.txt  punishes_*.txt  walls_*.txt  taunts_*.txt     combo data, as in t7ghost\combos (walls_ = wall combo
//                              enders; punishes_*_candidates files are skipped, as there)
//   ghost_players.txt          Ghost Players, the same format as t7ghost\tournament\ghost_players.txt
//   <a folder with ghost_players.txt, or named "tournament">\pictures\<player name>.png / .jpg / .jpeg
//   ...\winner\<Ghost profile name>.png / .jpg / .jpeg
#pragma once
#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "tourney_text.hpp" // 5.10 Part B: the Ghost Tournament's own texts by name (ttext::get - used by the tournament files)

namespace addons {

struct GhostProfile
{
	int char_id = -1;
	std::string name;   // the profile's own name ("Leo-P901")
	int frames = 0;
	std::wstring path;  // the .t7p
	std::string pack;   // the add-on's name (log, F1)
};

// everything Ghost-related in the add-ons that are switched on, as of the last scan (any thread)
struct GhostFiles
{
	std::vector<GhostProfile> profiles; // name clashes NOT removed yet (merge_index does that)
	std::vector<std::wstring> routes, punishes, wall_enders, taunts;
	std::vector<std::wstring> players;         // ghost_players.txt files
	std::vector<std::wstring> tournament_dirs; // with a trailing \ : pictures\ and winner\ are looked up below them
};
GhostFiles ghost_files();

// Second round, step 5.8: the Ghost AI presets of the add-ons that are switched on (presets.txt / presets_*.txt, see
// addons_core.hpp), for F1's "Ghost AI Preset" list and the settings reader. Names are unique (the first add-on in
// A-Z order keeps a name) and never a built-in preset's name.
struct AiPreset
{
	std::string name, pack, description;
	int reaction = 11, read = 60, guard = 80, decision = 70, adapt = 70, throw_break = 50, punish = 75, combo = 1;
	bool walls = true, timers = true;
};
std::vector<AiPreset> ai_presets(); // as of the last scan (any thread)
bool ai_presets_ready();            // this game start's first scan is done: a name that is not listed now is gone

// Second round, step 5.9: the warmup animations of the add-ons that are switched on (file rules: addons_core.hpp),
// for the warmup module (warmup.hpp picks one when a fighter's warmup starts; warmup_sound.hpp plays its sounds).
// The author's design (2026-12-05): an add-on animation JOINS a pool with the mod's standard animation of that
// character + situation; "Enable this Animation Only" takes the standard animation out of it.
struct WarmupCue { int frame = 0; std::string ev; };
struct WarmupAnim
{
	std::string id;    // one per version of its files and tuning: the warmup module's cache key
	std::string name;  // "Leo_Round1" (log)
	std::string pack;  // the add-on's name (log, the sound timing keys' message)
	int ch = -1, sit = -1;
	std::wstring body, hand[2]; // full paths; both hands or none ("")
	int blend = -1, cut = -1, cutstart = -1, pin = -1, travel = -1; // its folder's tuning.txt; -1 = the mod's default
	std::vector<WarmupCue> cues; // its folder's sounds.txt
	std::wstring sounds;         // the sounds.txt the sound timing keys write to; "" = the add-on is a zip (read only)
};
struct WarmupPool
{
	bool standard = true; // the mod's own animation (t7ghost\warmup) may play
	std::vector<std::shared_ptr<const WarmupAnim>> anims;
};
WarmupPool warmup_pool(int ch, int sit); // as of the last scan / checkbox (any thread; a short lock of its own)
// the sound timing keys (Insert / Delete) on an add-on animation: adds a sound line / removes the animation's last
// one in the add-on's sounds.txt. msg = what F1 shows. false = nothing changed.
bool warmup_cue_edit(const WarmupAnim &a, bool add, int frame, const std::string &ev, std::string &msg);

// Second round, step 5.10: the names Text add-ons change (rules: addons_core.hpp). The author's decisions
// (2026-12-05): names only; character / stage names show online too; a Text add-on's name overrules a stage mod's.
//  - game_text: asked by the game's text lookup hook (stages_cs.hpp text_hook) for EVERY key the game looks up -
//    nullptr = not renamed (one atomic read when no Text add-on renames anything). The pointer stays valid for the
//    session (the game may keep it).
//  - stage_mod_text: a stage mod's shown name (as the Custom Stage Framework would show it) -> the add-on's name
//    for it, or nullptr.
//  - ghost_names: the display names for a Ghost of that character (Ghost Battle, Survival, Team Battle - not the
//    Ghost Tournament); empty = the name the game gives it.
//  - menu_*: the same names for the mod's OWN Ghost Battle menus (the Stage row of "Choose a specific Opponent
//    and Stage", "Next Opponent: ...", "Rematch - ..."; author 2026-12-05: "Yes, for names only"), as the add-on
//    writes them (no capitals forced); "" = not renamed. Never for F1.
const char *game_text(const char *key);
const char *stage_mod_text(const char *shown_name);
std::vector<std::wstring> ghost_names(int ch);
std::string menu_char_name(int ch);
std::string menu_stage_name(int stage_id);
std::string menu_stage_mod_name(const std::string &mod_name);
// 5.10 Part C, for the Stage Select titles the Custom Stage Framework makes (stages_art.hpp): the name a Text add-on
// gives a stage mod / the game stage whose title is SS_ST_NAME_<art code>; "" = none
std::string title_stage_mod(const std::string &mod_name);
std::string title_stage_code(const std::string &art_code);
// ... and a maker's own title picture for it (a PNG's path, UTF-8): it comes before the drawn name
std::string title_image_stage_mod(const std::string &mod_name);
std::string title_image_stage_code(const std::string &art_code);

// one line of profiles\index.txt, or an add-on profile (path filled)
struct IndexRow
{
	int char_id = -1;
	std::string name;
	int frames = 0;
	std::wstring path; // "" = a shipped profile (profiles\<name>.t7p)
};

inline std::string lower_name(std::string s)
{
	for (char &c : s)
		if (c >= 'A' && c <= 'Z')
			c = char(c - 'A' + 'a');
	return s;
}

// The profile list per character: the shipped ones first, in their own order (so the main Ghost of "hybrid" and the
// tournament's profile name stay what they were), then the add-ons' by size. An add-on profile whose name a shipped
// profile or an earlier add-on profile already has (upper / lower case ignored) is left out -> `skipped`.
inline std::map<int, std::vector<IndexRow>> merge_index(const std::vector<IndexRow> &shipped, const std::vector<GhostProfile> &packs,
	std::vector<GhostProfile> *skipped = nullptr)
{
	std::map<int, std::vector<IndexRow>> out;
	std::vector<std::string> names;
	for (const IndexRow &r : shipped)
		out[r.char_id].push_back(r), names.push_back(lower_name(r.name));
	std::vector<GhostProfile> sorted = packs;
	std::stable_sort(sorted.begin(), sorted.end(), [](const GhostProfile &a, const GhostProfile &b) { return a.frames > b.frames; });
	for (const GhostProfile &p : sorted)
	{
		const std::string low = lower_name(p.name);
		if (p.char_id < 0 || p.name.empty() || std::find(names.begin(), names.end(), low) != names.end())
		{
			if (skipped)
				skipped->push_back(p);
			continue;
		}
		names.push_back(low);
		out[p.char_id].push_back({ p.char_id, p.name, p.frames, p.path });
	}
	return out;
}

} // namespace addons
