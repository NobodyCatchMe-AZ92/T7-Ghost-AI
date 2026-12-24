// v2.0 W5 step 5.1 (2026-12-05): add-on support, the part that needs no game and no Windows calls - pure functions,
// namespace addc, unit-tested in tests/addons_test.cpp. The scan itself is src/addons.hpp.
//
// The author's design (plan file, W5 section "as agreed 2026-12-05"):
//  - an add-on = a folder, a .zip or a loose .pak / .dll / .asi in Win64\t7ghost\!ADD-ONs\;
//  - `pack.txt` is OPTIONAL. Without one the name is the folder / file name and the TYPE is guessed from the
//    contents; with one, its lines override the guess and add author / version / description;
//  - F1 > Add-Ons shows a sub-section per type: Ghost Data, Ghost Tournament, Costumes, HUD, Sound, Other Game Files,
//    Plugins. An add-on with several types is listed once, under its main type ("also contains: ...").
//
// pack.txt (every line optional, any order, upper / lower case free, "=" or ":" between key and value; lines starting
// with # ; or // are comments; unknown lines are ignored):
//     name = Example Pack
//     author = Somebody
//     version = 1.0
//     type = Costumes, Sound
//     description = One or more lines; several description lines are joined.
// Every other "key = value" line is kept (Manifest::other) for the steps that need it (plugins, 5.4).
//
// What a pak holds decides its type (surveyed on 116 real pak mods, the project log 2026-12-05): Content/Character/ = costumes
// (their thumbnails under UI_common/Texture2D/ReplaceImages come along and do not make the pak a HUD mod),
// Content/UI_* = HUD, Content/WwiseAudio or Sound (.wem / .bnk) = sound, Content/Maps/stgNN_*.umap = a STAGE (those
// belong in Win64\Custom Stage Framework\, the author's answer 4), Content/Modders/ = a modder's own asset folder
// (says nothing), anything else = Other Game Files.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "stagelayout.hpp" // stlay::Inflate (our own inflate, written for W4's compressed paks)
#include "warmup_names.hpp" // 5.9: the character / situation names of warmup animation files
#include "tourney_text.hpp" // 5.10 B: the Ghost Tournament's own texts by name (pure, namespace ttext)

namespace addc {

// kLifebars (v2.0 W7, author 2026-12-13): a pak that changes the fight HUD's lifebar (its frame / fill pictures or the
// gauge movie) - a Player Customization item (lifebars.hpp) instead of always on; its other HUD files go with it
enum Kind { kNone = -1, kGhostData = 0, kTournament, kPresets, kWarmups, kText, kCostumes, kHud, kLifebars, kSound, kOtherFiles, kPlugins, kKinds };

// the F1 sub-section names (author 2026-12-05)
inline const char *kind_name(int k)
{
	static const char *const names[kKinds] = { "Ghost Data", "Ghost Tournament", "Ghost AI Presets", "Warmups", "Text", "Costumes", "HUD", "Lifebars", "Sound", "Other Game Files", "Plugins" };
	return k >= 0 && k < kKinds ? names[k] : "Not Loaded";
}

inline std::string lower(std::string s)
{
	for (char &c : s)
		if (c >= 'A' && c <= 'Z')
			c = char(c - 'A' + 'a');
	return s;
}

inline std::string trim(const std::string &s)
{
	size_t a = 0, b = s.size();
	while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n'))
		++a;
	while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n'))
		--b;
	return s.substr(a, b - a);
}

inline bool ends_with(const std::string &s, const char *tail)
{
	const size_t n = strlen(tail);
	return s.size() >= n && s.compare(s.size() - n, n, tail) == 0;
}

inline bool starts_with(const std::string &s, const char *head) { return s.compare(0, strlen(head), head) == 0; }

// a word of a "type =" line -> the kind (spaces, - and _ do not matter: "Ghost Data", "ghost-data", "GhostData")
inline int kind_from_word(const std::string &word)
{
	std::string w;
	for (char c : lower(word))
		if (c != ' ' && c != '\t' && c != '-' && c != '_')
			w += c;
	static const struct { const char *word; int kind; } table[] = {
		{ "ghostdata", kGhostData }, { "ghost", kGhostData }, { "ghosts", kGhostData }, { "profiles", kGhostData },
		{ "profile", kGhostData }, { "combos", kGhostData }, { "walls", kGhostData },
		{ "ghosttournament", kTournament }, { "tournament", kTournament }, { "ghostplayers", kTournament },
		{ "ghostplayer", kTournament },
		{ "presets", kPresets }, { "preset", kPresets }, { "aipresets", kPresets }, { "aipreset", kPresets },
		{ "ghostaipresets", kPresets }, { "ghostaipreset", kPresets }, { "difficulty", kPresets },
		{ "warmups", kWarmups }, { "warmup", kWarmups }, { "warmupanimations", kWarmups }, { "warmupanimation", kWarmups },
		{ "animations", kWarmups }, { "animation", kWarmups },
		{ "text", kText }, { "texts", kText }, { "names", kText }, { "translation", kText }, { "language", kText },
		{ "costumes", kCostumes }, { "costume", kCostumes }, { "skin", kCostumes }, { "skins", kCostumes },
		{ "specialskin", kCostumes }, { "specialskins", kCostumes }, { "outfit", kCostumes }, { "outfits", kCostumes },
		{ "hud", kHud }, { "ui", kHud }, { "interface", kHud }, { "menu", kHud }, { "menus", kHud },
		{ "lifebar", kLifebars }, { "lifebars", kLifebars }, { "lifegauge", kLifebars }, { "lifegauges", kLifebars },
		{ "healthbar", kLifebars }, { "healthbars", kLifebars },
		{ "sound", kSound }, { "sounds", kSound }, { "audio", kSound }, { "voice", kSound }, { "voices", kSound },
		{ "voicepack", kSound }, { "announcer", kSound }, { "announcerpack", kSound }, { "sfx", kSound },
		{ "soundeffects", kSound }, { "music", kSound },
		{ "othergamefiles", kOtherFiles }, { "other", kOtherFiles }, { "gamefiles", kOtherFiles }, { "files", kOtherFiles },
		{ "pak", kOtherFiles }, { "paks", kOtherFiles }, { "graphics", kOtherFiles }, { "effects", kOtherFiles },
		{ "plugins", kPlugins }, { "plugin", kPlugins }, { "code", kPlugins }, { "dll", kPlugins }, { "asi", kPlugins },
	};
	for (const auto &t : table)
		if (w == t.word)
			return t.kind;
	return kNone;
}

// ---------------------------------------------------------------- pack.txt
struct Manifest
{
	bool present = false;
	std::string name, author, version, description;
	std::vector<int> kinds;                    // the "type" line's kinds, in the order written (no doubles)
	std::map<std::string, std::string> other;  // every other key (lower case) = value
	std::vector<std::string> problems;         // shown in red in F1
};

// UTF-16 LE text (Notepad's "Unicode") -> UTF-8
inline std::string utf16le_to_utf8(const std::string &s, size_t from)
{
	std::string out;
	for (size_t i = from; i + 1 < s.size(); i += 2)
	{
		uint32_t c = uint8_t(s[i]) | (uint32_t(uint8_t(s[i + 1])) << 8);
		if (c >= 0xD800 && c < 0xDC00 && i + 3 < s.size())
		{
			const uint32_t d = uint8_t(s[i + 2]) | (uint32_t(uint8_t(s[i + 3])) << 8);
			if (d >= 0xDC00 && d < 0xE000)
				c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00), i += 2;
		}
		if (c < 0x80)
			out += char(c);
		else if (c < 0x800)
			out += char(0xC0 | (c >> 6)), out += char(0x80 | (c & 0x3F));
		else if (c < 0x10000)
			out += char(0xE0 | (c >> 12)), out += char(0x80 | ((c >> 6) & 0x3F)), out += char(0x80 | (c & 0x3F));
		else
			out += char(0xF0 | (c >> 18)), out += char(0x80 | ((c >> 12) & 0x3F)), out += char(0x80 | ((c >> 6) & 0x3F)), out += char(0x80 | (c & 0x3F));
	}
	return out;
}

// a value for F1: no control characters, quotes around the whole value dropped, at most `max` bytes (cut at a
// character boundary)
inline std::string clean_value(std::string v, size_t max)
{
	v = trim(v);
	if (v.size() >= 2 && ((v.front() == '"' && v.back() == '"') || (v.front() == '\'' && v.back() == '\'')))
		v = trim(v.substr(1, v.size() - 2));
	for (char &c : v)
		if (uint8_t(c) < 0x20 || c == 0x7F)
			c = ' ';
	if (v.size() > max)
	{
		size_t n = max;
		while (n > 0 && (uint8_t(v[n]) & 0xC0) == 0x80)
			--n;
		v = v.substr(0, n) + "...";
	}
	return v;
}

inline Manifest parse_manifest(std::string text)
{
	Manifest m;
	m.present = true;
	if (text.size() >= 2 && uint8_t(text[0]) == 0xFF && uint8_t(text[1]) == 0xFE)
		text = utf16le_to_utf8(text, 2);
	else if (text.size() >= 3 && uint8_t(text[0]) == 0xEF && uint8_t(text[1]) == 0xBB && uint8_t(text[2]) == 0xBF)
		text.erase(0, 3);
	size_t pos = 0;
	while (pos <= text.size())
	{
		size_t end = text.find('\n', pos);
		if (end == std::string::npos)
			end = text.size();
		const std::string line = trim(text.substr(pos, end - pos));
		pos = end + 1;
		if (line.empty() || line[0] == '#' || line[0] == ';' || starts_with(line, "//"))
			continue;
		const size_t sep = line.find_first_of("=:");
		if (sep == std::string::npos || sep == 0)
			continue; // not a "key = value" line: ignored (tolerant reader)
		std::string key = lower(trim(line.substr(0, sep)));
		const std::string val = line.substr(sep + 1);
		if (key == "name" || key == "title")
			m.name = clean_value(val, 80);
		else if (key == "author" || key == "authors" || key == "by" || key == "creator")
			m.author = clean_value(val, 80);
		else if (key == "version" || key == "ver")
			m.version = clean_value(val, 40);
		else if (key == "description" || key == "desc" || key == "about")
		{
			const std::string d = clean_value(val, 600);
			if (!d.empty())
				m.description = clean_value(m.description.empty() ? d : m.description + " " + d, 600);
		}
		else if (key == "type" || key == "types" || key == "kind" || key == "kinds")
		{
			size_t p = 0;
			const std::string v = val;
			while (p <= v.size())
			{
				size_t e = v.find_first_of(",;/+|", p);
				if (e == std::string::npos)
					e = v.size();
				const std::string word = clean_value(v.substr(p, e - p), 40);
				p = e + 1;
				if (word.empty())
					continue;
				const int k = kind_from_word(word);
				if (k == kNone)
					m.problems.push_back("pack.txt: unknown type \"" + word + "\" (known: Ghost Data, Ghost Tournament, Ghost AI Presets, Warmups, Text, Costumes, HUD, Sound, Other Game Files, Plugin)");
				else if (std::find(m.kinds.begin(), m.kinds.end(), k) == m.kinds.end())
					m.kinds.push_back(k);
			}
		}
		else
			m.other[key] = clean_value(val, 200);
	}
	return m;
}

// ---------------------------------------------------------------- what the files say
// combo data by file name (lower case, no folder), as load_brain reads t7ghost\combos: routes_*.txt, punishes_*.txt
// (not the *_candidates* work files), walls_*.txt (wall combo enders), taunts_*.txt
enum Combo { kNotCombo = -1, kRoutes = 0, kPunishes, kWallEnders, kTaunts };
inline int combo_data(const std::string &file)
{
	if (!ends_with(file, ".txt"))
		return kNotCombo;
	if (starts_with(file, "routes_"))
		return kRoutes;
	if (starts_with(file, "punishes_"))
		return file.find("_candidates") == std::string::npos ? kPunishes : kNotCombo;
	if (starts_with(file, "walls_"))
		return kWallEnders;
	if (starts_with(file, "taunts_"))
		return kTaunts;
	return kNotCombo;
}

// ---------------------------------------------------------------- Ghost AI presets (second round, step 5.8)
// A preset file = presets.txt or presets_<anything>.txt, anywhere in an add-on. One [block] per preset, the block
// name = the preset's name in F1's "Ghost AI Preset" list; its lines are the Ghost AI Settings sliders under the
// names t7ghost.ini [ai] uses:
//     [Tournament Level]
//     description = Shown under the list when this preset is chosen.
//     reaction_frames = 11        0..60 (frames; 60 = one second)
//     input_read_chance = 60      0..100 (%)
//     guard_skill = 80            0..100
//     decision_skill = 70         0..100
//     adapt = 70                  0..100
//     throw_break_chance = 50     0..100
//     punish_proficiency = 75     0..100
//     combo_style = 1             0 = the player's own habits, 1 = full combos, 2 = as t7ghost.ini describes
//     wall_awareness = 1          1 / 0 (yes / no, on / off)
//     timer_awareness = 1
// A value that is left out = the built-in "Challenging" preset's. Out of range = clamped, with a red line.
struct Preset
{
	std::string name, description;
	int reaction = 11, read = 60, guard = 80, decision = 70, adapt = 70, throw_break = 50, punish = 75, combo = 1;
	bool walls = true, timers = true;
};
constexpr int kPresetNameMax = 48;

inline bool preset_file(const std::string &file) // lower case, no folder
{
	return file == "presets.txt" || (starts_with(file, "presets_") && ends_with(file, ".txt"));
}
// the names of F1's own entries (lower case): an add-on's preset cannot take one
inline bool builtin_preset_name(const std::string &low)
{
	for (const char *n : { "custom settings", "basic", "medium challenge", "challenging", "very challenging", "unfair" })
		if (low == n)
			return true;
	return false;
}
// a preset's name as it is kept: one line, no [ ], at most kPresetNameMax characters
inline std::string preset_name(const std::string &raw)
{
	std::string s;
	for (char c : raw)
		if (c != '[' && c != ']')
			s += c;
	s = clean_value(s, 4096);
	if (s.size() > size_t(kPresetNameMax)) // cut at a character boundary, with no "..." (it is a name, and a folder's too)
	{
		size_t n = kPresetNameMax;
		while (n > 0 && (uint8_t(s[n]) & 0xC0) == 0x80)
			--n;
		s = trim(s.substr(0, n));
	}
	return s;
}
inline void parse_presets(std::string text, std::vector<Preset> &out, std::vector<std::string> &problems)
{
	if (text.size() >= 2 && uint8_t(text[0]) == 0xFF && uint8_t(text[1]) == 0xFE)
		text = utf16le_to_utf8(text, 2);
	else if (text.size() >= 3 && uint8_t(text[0]) == 0xEF && uint8_t(text[1]) == 0xBB && uint8_t(text[2]) == 0xBF)
		text.erase(0, 3);
	static const struct { const char *key; int Preset::*v; int min, max; } ints[] = {
		{ "reaction_frames", &Preset::reaction, 0, 60 }, { "input_read_chance", &Preset::read, 0, 100 },
		{ "guard_skill", &Preset::guard, 0, 100 }, { "decision_skill", &Preset::decision, 0, 100 }, { "adapt", &Preset::adapt, 0, 100 },
		{ "throw_break_chance", &Preset::throw_break, 0, 100 }, { "punish_proficiency", &Preset::punish, 0, 100 },
		{ "combo_style", &Preset::combo, 0, 2 } };
	static const struct { const char *key; bool Preset::*v; } bools[] = { { "wall_awareness", &Preset::walls }, { "timer_awareness", &Preset::timers } };
	std::vector<std::string> names;
	Preset cur;
	bool open = false, keep = false;
	const auto close = [&] {
		if (open && keep)
			out.push_back(cur);
		open = keep = false;
	};
	size_t pos = 0;
	while (pos <= text.size())
	{
		size_t end = text.find('\n', pos);
		if (end == std::string::npos)
			end = text.size();
		const std::string line = trim(text.substr(pos, end - pos));
		pos = end + 1;
		if (line.empty() || line[0] == '#' || line[0] == ';' || starts_with(line, "//"))
			continue;
		if (line[0] == '[')
		{
			close();
			cur = Preset();
			open = true;
			const size_t e = line.rfind(']');
			cur.name = preset_name(line.substr(1, e == std::string::npos ? std::string::npos : e - 1));
			const std::string low = lower(cur.name);
			if (cur.name.empty())
				problems.push_back("a preset without a name ([ ] is empty) is left out.");
			else if (builtin_preset_name(low))
				problems.push_back("\"" + cur.name + "\" is the name of a built-in preset - left out. Give it another name.");
			else if (std::find(names.begin(), names.end(), low) != names.end())
				problems.push_back("\"" + cur.name + "\" is in this file twice - the second one is left out.");
			else
				keep = true, names.push_back(low);
			continue;
		}
		const size_t sep = line.find_first_of("=:");
		if (!open || sep == std::string::npos || sep == 0)
			continue; // text before the first [block], or not a "key = value" line
		if (!keep)
			continue;
		const std::string key = lower(trim(line.substr(0, sep)));
		const std::string val = clean_value(line.substr(sep + 1), 600);
		const std::string who = "\"" + cur.name + "\": ";
		bool known = false;
		if (key == "description" || key == "desc" || key == "about")
		{
			if (!val.empty())
				cur.description = clean_value(cur.description.empty() ? val : cur.description + " " + val, 600);
			continue;
		}
		for (const auto &k : ints)
			if (key == k.key)
			{
				known = true;
				char *stop = nullptr;
				const long n = strtol(val.c_str(), &stop, 10);
				if (val.empty() || stop == val.c_str() || *stop)
					problems.push_back(who + key + " = \"" + val + "\" is not a number - the Challenging value is used.");
				else if (n < k.min || n > k.max)
				{
					cur.*k.v = int(n < k.min ? k.min : k.max);
					problems.push_back(who + key + " = " + val + " is outside " + std::to_string(k.min) + ".." + std::to_string(k.max) + " - " +
						std::to_string(cur.*k.v) + " is used.");
				}
				else
					cur.*k.v = int(n);
			}
		for (const auto &k : bools)
			if (key == k.key)
			{
				known = true;
				const std::string v = lower(val);
				if (v == "1" || v == "yes" || v == "on" || v == "true")
					cur.*k.v = true;
				else if (v == "0" || v == "no" || v == "off" || v == "false")
					cur.*k.v = false;
				else
					problems.push_back(who + key + " = \"" + val + "\" is not 1 or 0 - it stays on.");
			}
		if (!known)
			problems.push_back(who + "\"" + key + "\" is not a Ghost AI setting - the line is ignored.");
	}
	close();
}
// the file for one preset (the export button; also a template for makers)
inline std::string preset_text(const Preset &p)
{
	std::string t = "; T7 Single Player Expansion - Ghost AI presets. One [block] per preset; the block name is the preset's name in\n"
		"; F1 > Ghost AI Settings > Ghost AI Preset. The lines are the Ghost AI Settings sliders (the names of t7ghost.ini [ai]).\n"
		"; A line that is left out takes the built-in \"Challenging\" value. Lines starting with ; are comments.\n\n";
	t += "[" + preset_name(p.name) + "]\n";
	if (!p.description.empty())
		t += "description = " + clean_value(p.description, 600) + "\n";
	t += "reaction_frames = " + std::to_string(p.reaction) + "\ninput_read_chance = " + std::to_string(p.read) + "\nguard_skill = " + std::to_string(p.guard) +
		"\ndecision_skill = " + std::to_string(p.decision) + "\nadapt = " + std::to_string(p.adapt) + "\nthrow_break_chance = " + std::to_string(p.throw_break) +
		"\npunish_proficiency = " + std::to_string(p.punish) + "\ncombo_style = " + std::to_string(p.combo) + "\nwall_awareness = " + (p.walls ? "1" : "0") +
		"\ntimer_awareness = " + (p.timers ? "1" : "0") + "\n";
	return t;
}

// ---------------------------------------------------------------- warmup animations (second round, step 5.9)
// A Warmups add-on holds animation files named as the mod's own in t7ghost\warmup:
//     <Character>_<Round1|Up|Down|Final>.bin          the body (0xC8 animation, 23 bones)
//     <Character>_<...>_HandL.bin / _HandR.bin        its fingers (19 bones each; both or none)
// and, optionally, IN THE SAME FOLDER as the animations they are for:
//     tuning.txt      "<Character>[_<Situation>] blend=.. cut=.. cutstart=.. pin=.. travel=.."  (as warmup\tuning.txt)
//     sounds.txt      "<Character>_<Situation> <frame> <sound event>"                           (as warmup\sounds.txt)
// Several animations for one character + situation = one sub-folder each. The author's design (2026-12-05): an add-on
// animation JOINS a pool with the mod's standard animation for that character + situation; each has two checkboxes,
// "Enable Animation" (in the pool or not) and "Enable this Animation Only" (the standard animation is off and this
// one always plays; ticking it unticks every other add-on animation of the same situation).
struct WarmupFile
{
	std::string character; // as written in the file name
	int ch = -1;           // the game's character id; -1 = not a name the mod knows
	int sit = -1;
	int hand = -1;         // -1 = the body, 0 = _HandL, 1 = _HandR
};

// file: a file name without its folder. false = not named like a warmup animation.
inline bool warmup_file(const std::string &file_in, WarmupFile &out)
{
	const std::string file = lower(file_in);
	if (!ends_with(file, ".bin"))
		return false;
	std::string stem = file_in.substr(0, file_in.size() - 4);
	out.hand = -1;
	if (ends_with(lower(stem), "_handl"))
		out.hand = 0, stem.resize(stem.size() - 6);
	else if (ends_with(lower(stem), "_handr"))
		out.hand = 1, stem.resize(stem.size() - 6);
	const size_t us = stem.rfind('_');
	if (us == std::string::npos || us == 0)
		return false;
	out.sit = wnames::sit_by_file(stem.substr(us + 1));
	if (out.sit < 0)
		return false;
	out.character = stem.substr(0, us);
	const wnames::Char *c = wnames::by_file(out.character);
	out.ch = c ? c->id : -1;
	return true;
}

// "Leo_Round1" - the name tuning.txt, sounds.txt and the log use
inline std::string warmup_name(int ch, int sit)
{
	const wnames::Char *c = wnames::by_id(ch);
	return c && sit >= 0 && sit < wnames::kSits ? std::string(c->file) + "_" + wnames::kSitFiles[sit] : std::string();
}
// "Leo - Round 1" for F1
inline std::string warmup_label(int ch, int sit)
{
	const wnames::Char *c = wnames::by_id(ch);
	return c && sit >= 0 && sit < wnames::kSits ? std::string(c->label) + " - " + wnames::kSitLabels[sit] : std::string();
}

// Is this file a whole animation the warmup code can hand to the game? A file from somebody else is never trusted:
// the game reads `frames` x `bones` values from it, so a file shorter than its own header says would make the game
// read past its end. "" = fine, else why not.
constexpr int kWarmupBodyBones = 23, kWarmupHandBones = 19, kWarmupMinFrames = 60;
inline std::string warmup_bin_problem(const uint8_t *d, size_t n, bool hand)
{
	if (n < 8 || d[0] != 0xC8)
		return "is not an animation file of the kind the mod plays (see the guide)";
	const uint32_t bones = uint32_t(d[2]) | (uint32_t(d[3]) << 8);
	const uint64_t frames = uint32_t(d[4]) | (uint32_t(d[5]) << 8) | (uint32_t(d[6]) << 16) | (uint32_t(d[7]) << 24);
	const uint32_t want = hand ? kWarmupHandBones : kWarmupBodyBones;
	if (bones != want)
		return "has " + std::to_string(bones) + " bones, a " + (hand ? "hand" : "body") + " animation has " + std::to_string(want);
	if (!hand && frames < uint64_t(kWarmupMinFrames))
		return "is only " + std::to_string(frames) + " frames long (at least " + std::to_string(kWarmupMinFrames) + " = one second)";
	if (frames < 1 || frames > 36000 || uint64_t(n) < 8 + uint64_t(bones) * 4 + frames * bones * 12)
		return "is cut short or damaged (its size does not match its frame count)";
	return {};
}

// text files: BOM / Notepad "Unicode" handled as in pack.txt
inline std::string plain_text(std::string text)
{
	if (text.size() >= 2 && uint8_t(text[0]) == 0xFF && uint8_t(text[1]) == 0xFE)
		return utf16le_to_utf8(text, 2);
	if (text.size() >= 3 && uint8_t(text[0]) == 0xEF && uint8_t(text[1]) == 0xBB && uint8_t(text[2]) == 0xBF)
		text.erase(0, 3);
	return text;
}
inline std::vector<std::string> words_of(const std::string &line)
{
	std::vector<std::string> out;
	size_t i = 0;
	while (i < line.size())
	{
		while (i < line.size() && (line[i] == ' ' || line[i] == '\t' || line[i] == '\r'))
			++i;
		size_t j = i;
		while (j < line.size() && line[j] != ' ' && line[j] != '\t' && line[j] != '\r')
			++j;
		if (j > i)
			out.push_back(line.substr(i, j - i));
		i = j;
	}
	return out;
}
inline bool whole_number(const std::string &s, int &out)
{
	if (s.empty() || s.size() > 6)
		return false;
	for (char c : s)
		if (c < '0' || c > '9')
			return false;
	out = atoi(s.c_str());
	return true;
}

// tuning.txt. -1 = not set (the mod's default applies). The limits are warmup.hpp's.
struct WarmupTune { int blend = -1, cut = -1, cutstart = -1, pin = -1, travel = -1; };
inline void parse_warmup_tuning(const std::string &text_in, std::map<std::string, WarmupTune> &out, std::vector<std::string> &problems)
{
	const std::string text = plain_text(text_in);
	size_t pos = 0;
	while (pos <= text.size())
	{
		size_t end = text.find('\n', pos);
		if (end == std::string::npos)
			end = text.size();
		std::string line = text.substr(pos, end - pos);
		pos = end + 1;
		line = line.substr(0, line.find('#'));
		const std::vector<std::string> w = words_of(line);
		if (w.empty())
			continue;
		const std::string key = lower(w[0]);
		if (starts_with(key, "lifebarfade"))
		{
			problems.push_back("\"" + w[0] + "\" is a setting of the whole mod - it is not read from an add-on.");
			continue;
		}
		// the name: a character, or a character's animation
		const size_t us = key.rfind('_');
		const bool anim = us != std::string::npos && wnames::sit_by_file(key.substr(us + 1)) >= 0;
		if (!wnames::by_file(anim ? key.substr(0, us) : key))
		{
			problems.push_back("\"" + w[0] + "\" is not a character or an animation name (like Leo or Leo_Round1).");
			continue;
		}
		WarmupTune &t = out[key]; // several lines for one name add up
		for (size_t i = 1; i < w.size(); ++i)
		{
			const size_t eq = w[i].find('=');
			const std::string k = lower(w[i].substr(0, eq));
			int v = 0;
			if (eq == std::string::npos || !whole_number(w[i].substr(eq + 1), v))
			{
				problems.push_back(w[0] + ": \"" + w[i] + "\" is not a setting=number pair.");
				continue;
			}
			if (k == "blend")
				t.blend = std::clamp(v, 0, 240);
			else if (k == "cut")
				t.cut = std::clamp(v, 0, 600);
			else if (k == "cutstart")
				t.cutstart = std::clamp(v, 0, 600);
			else if (k == "pin")
				t.pin = v ? 1 : 0;
			else if (k == "travel")
				t.travel = std::clamp(v, 0, 200);
			else
				problems.push_back(w[0] + ": \"" + w[i].substr(0, eq) + "\" is not a setting (blend, cut, cutstart, pin, travel).");
		}
	}
}
// the character's line, then the animation's own line (it wins) - as warmup.hpp reads its own tuning.txt
inline WarmupTune warmup_tune(const std::map<std::string, WarmupTune> &all, int ch, int sit)
{
	WarmupTune t;
	const wnames::Char *c = wnames::by_id(ch);
	if (!c)
		return t;
	for (const std::string &k : { lower(c->file), lower(warmup_name(ch, sit)) })
		if (auto it = all.find(k); it != all.end())
		{
			const WarmupTune &s = it->second;
			t.blend = s.blend >= 0 ? s.blend : t.blend, t.cut = s.cut >= 0 ? s.cut : t.cut;
			t.cutstart = s.cutstart >= 0 ? s.cutstart : t.cutstart, t.pin = s.pin >= 0 ? s.pin : t.pin;
			t.travel = s.travel >= 0 ? s.travel : t.travel;
		}
	return t;
}

// sounds.txt: "<Character>_<Situation> <frame> <sound event>" ('#' or ';' starts a comment line)
struct WarmupCueLine { int ch = -1, sit = -1, frame = 0; std::string ev; };
inline bool warmup_cue_line(const std::string &line, WarmupCueLine &c)
{
	const std::vector<std::string> w = words_of(line);
	WarmupFile f;
	if (w.size() != 3 || !warmup_file(w[0] + ".bin", f) || f.ch < 0 || f.hand >= 0 || !whole_number(w[1], c.frame))
		return false;
	c.ch = f.ch, c.sit = f.sit, c.ev = w[2];
	return true;
}
inline void parse_warmup_cues(const std::string &text_in, std::vector<WarmupCueLine> &out, std::vector<std::string> &problems)
{
	const std::string text = plain_text(text_in);
	size_t pos = 0;
	while (pos <= text.size())
	{
		size_t end = text.find('\n', pos);
		if (end == std::string::npos)
			end = text.size();
		const std::string line = trim(text.substr(pos, end - pos));
		pos = end + 1;
		if (line.empty() || line[0] == '#' || line[0] == ';')
			continue;
		WarmupCueLine c;
		if (warmup_cue_line(line, c))
			out.push_back(c);
		else
			problems.push_back("\"" + clean_value(line, 40) + "\" is not a sound line (like Leo_Round1 25 a_sound_name).");
	}
}
// the sound timing keys on an add-on animation: the new sounds.txt text
inline std::string warmup_cues_add(std::string text, int ch, int sit, int frame, const std::string &ev)
{
	if (text.empty())
		text = "# Warmup sounds: <warmup animation> <frame> <sound event>. The frame counts from the warmup's first frame.\n";
	if (text.back() != '\n')
		text += '\n';
	return text + warmup_name(ch, sit) + " " + std::to_string(frame) + " " + ev + "\n";
}
// removes the LAST sound line of that animation; false = it has none
inline bool warmup_cues_remove_last(std::string &text, int ch, int sit, WarmupCueLine &removed)
{
	size_t pos = 0, at = std::string::npos, at_end = 0;
	while (pos < text.size())
	{
		size_t end = text.find('\n', pos);
		const size_t next = end == std::string::npos ? text.size() : end + 1;
		if (end == std::string::npos)
			end = text.size();
		const std::string line = trim(text.substr(pos, end - pos));
		WarmupCueLine c;
		if (!line.empty() && line[0] != '#' && line[0] != ';' && warmup_cue_line(line, c) && c.ch == ch && c.sit == sit)
			at = pos, at_end = next, removed = c;
		pos = next;
	}
	if (at == std::string::npos)
		return false;
	text.erase(at, at_end - at);
	return true;
}

// ---- the two checkboxes. One slot per add-on animation, add-ons in A-Z order.
enum { kWuOff = 0, kWuOn = 1, kWuOnly = 2 };
struct WarmupSlot
{
	int ch = -1, sit = -1;
	bool usable = false; // its add-on is loaded and ticked
	int state = kWuOn;
};
inline bool same_situation(const WarmupSlot &a, const WarmupSlot &b) { return a.ch == b.ch && a.sit == b.sit; }
// "Enable Animation" of slot i. Ticking it while another animation of the situation is "Only" ends that "Only": the
// pool is back (the author's OK 2026-12-05).
inline void warmup_tick_enable(std::vector<WarmupSlot> &s, size_t i, bool on)
{
	if (i >= s.size())
		return;
	if (!on)
	{
		s[i].state = kWuOff;
		return;
	}
	if (s[i].state == kWuOff)
		s[i].state = kWuOn;
	for (size_t j = 0; j < s.size(); ++j)
		if (j != i && same_situation(s[i], s[j]) && s[j].state == kWuOnly)
			s[j].state = kWuOn;
}
// "Enable this Animation Only" of slot i. Ticking it unticks every other add-on animation of the situation (the
// author's rule), those of switched-off add-ons too - so nothing comes back as a surprise later.
inline void warmup_tick_only(std::vector<WarmupSlot> &s, size_t i, bool on)
{
	if (i >= s.size())
		return;
	if (!on)
	{
		if (s[i].state == kWuOnly)
			s[i].state = kWuOn;
		return;
	}
	s[i].state = kWuOnly;
	for (size_t j = 0; j < s.size(); ++j)
		if (j != i && same_situation(s[i], s[j]))
			s[j].state = kWuOff;
}
// After a scan or an add-on's own checkbox: what the checkboxes show must be what plays. A usable "Only" rules its
// situation - the first one (A-Z) when a new install or a hand-edited ini made two; the other usable animations of
// that situation are unticked. true = a state changed.
inline bool warmup_normalise(std::vector<WarmupSlot> &s)
{
	bool changed = false;
	for (size_t i = 0; i < s.size(); ++i)
	{
		if (!s[i].usable || s[i].state != kWuOnly)
			continue;
		for (size_t j = 0; j < s.size(); ++j)
			if (j != i && s[j].usable && same_situation(s[i], s[j]) && s[j].state != kWuOff)
				s[j].state = kWuOff, changed = true;
	}
	return changed;
}
// the add-on animations that can play for a character + situation, and whether the mod's standard one can
inline std::vector<size_t> warmup_pool(const std::vector<WarmupSlot> &s, int ch, int sit, bool &standard)
{
	std::vector<size_t> out;
	standard = true;
	for (size_t i = 0; i < s.size(); ++i)
		if (s[i].usable && s[i].ch == ch && s[i].sit == sit && s[i].state == kWuOnly)
			out.push_back(i), standard = false;
	if (!out.empty())
	{
		out.resize(1);
		return out;
	}
	for (size_t i = 0; i < s.size(); ++i)
		if (s[i].usable && s[i].ch == ch && s[i].sit == sit && s[i].state == kWuOn)
			out.push_back(i);
	return out;
}

// ---------------------------------------------------------------- text (second round, step 5.10)
// A Text add-on = a file text.txt (every language) and / or text_<language>.txt (only while the game is set to that
// language; it wins over text.txt), anywhere in the add-on:
//     [characters]
//     Julia = Michelle                              the game's name of a character -> the name shown instead
//     [stages]
//     G Corp. Helipad (Night) = G Corp Helipad 2    a stage of the game, or a stage mod's name
//     [ghosts]
//     Leo = Lion Heart                              the name a Ghost of that character fights under (Ghost Battle,
//     Leo = Cave Explorer                           Survival, Team Battle); several lines = one at random per fight
//     [tournament]                                  (Part B) the mod's own Ghost Tournament texts, by name
// The author's rules (2026-12-05): NAMES only - never other game text, never the F1 menu; renamed character / stage
// names show online too; a Text add-on's name overrules a stage mod's own; the later add-on (A-Z) wins a clash;
// Ghost names are per character and not used in the Ghost Tournament (its Ghost Players have usernames).
// Left sides: upper / lower case, spaces and punctuation do not matter ("g corp helipad night").
constexpr const char *kTextLangs[] = { "us", "jp", "kr", "tw", "ar", "fr", "it", "de", "es", "ru", "br", "ns" }; // the game's own codes
inline std::string text_lang(const std::string &word) // "" = not a language
{
	static const struct { const char *alias, *code; } more[] = { { "en", "us" }, { "english", "us" }, { "ja", "jp" }, { "japanese", "jp" },
		{ "ko", "kr" }, { "korean", "kr" }, { "zh", "tw" }, { "chinese", "tw" }, { "arabic", "ar" }, { "french", "fr" }, { "italian", "it" },
		{ "german", "de" }, { "spanish", "es" }, { "russian", "ru" }, { "pt", "br" }, { "portuguese", "br" }, { "latam", "ns" } };
	const std::string w = lower(word);
	for (const char *c : kTextLangs)
		if (w == c)
			return c;
	for (const auto &m : more)
		if (w == m.alias)
			return m.code;
	return {};
}
// file: lower case, no folder. lang = "" for text.txt, the game's code for text_<language>.txt ("?" = an unknown one)
inline bool text_file(const std::string &file, std::string &lang)
{
	lang.clear();
	if (file == "text.txt")
		return true;
	if (!starts_with(file, "text_") || !ends_with(file, ".txt") || file.size() <= 9)
		return false;
	lang = text_lang(file.substr(5, file.size() - 9));
	if (lang.empty())
		lang = "?";
	return true;
}

// how names are compared: letters in capitals + digits; spaces and punctuation dropped; other alphabets as written
inline std::string norm_name(const std::string &s)
{
	std::string out;
	for (unsigned char c : s)
		if (c >= 'a' && c <= 'z')
			out += char(c - 'a' + 'A');
		else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c >= 0x80)
			out += char(c);
	return out;
}

constexpr size_t kTextNameMax = 64;
enum TextSection { kTxCharacters = 0, kTxStages, kTxGhosts, kTxTournament, kTxSections };
constexpr const char *kTextSectionNames[kTxSections] = { "characters", "stages", "ghosts", "tournament" };
struct TextFile
{
	std::vector<std::pair<std::string, std::string>> lines[kTxSections]; // left, right - as written, in file order
	bool empty() const
	{
		for (const auto &l : lines)
			if (!l.empty())
				return false;
		return true;
	}
};
inline void parse_text(const std::string &text_in, TextFile &out, std::vector<std::string> &problems)
{
	const std::string text = plain_text(text_in);
	int sec = -1;
	bool told_no_section = false;
	size_t pos = 0;
	while (pos <= text.size())
	{
		size_t end = text.find('\n', pos);
		if (end == std::string::npos)
			end = text.size();
		const std::string line = trim(text.substr(pos, end - pos));
		pos = end + 1;
		if (line.empty() || line[0] == ';' || line[0] == '#' || starts_with(line, "//"))
			continue;
		if (line[0] == '[')
		{
			const std::string name = lower(trim(line.substr(1, line.rfind(']') == std::string::npos ? std::string::npos : line.rfind(']') - 1)));
			sec = -1;
			for (int i = 0; i < kTxSections; ++i)
				if (name == kTextSectionNames[i] || name + "s" == kTextSectionNames[i])
					sec = i;
			if (sec < 0)
				problems.push_back("[" + clean_value(name, 30) + "] is not a section (characters, stages, ghosts, tournament) - its lines are skipped."), sec = -2;
			continue;
		}
		if (sec == -2)
			continue;
		if (sec < 0)
		{
			if (!told_no_section)
				problems.push_back("lines before the first [section] are skipped."), told_no_section = true;
			continue;
		}
		const size_t eq = line.find('=');
		std::string left = eq == std::string::npos ? std::string() : trim(line.substr(0, eq)), right = eq == std::string::npos ? std::string() : trim(line.substr(eq + 1));
		if (right.size() >= 2 && right.front() == '"' && right.back() == '"')
			right = trim(right.substr(1, right.size() - 2));
		for (char &c : right)
			if (static_cast<unsigned char>(c) < 0x20)
				c = ' ';
		if (left.empty() || right.empty())
		{
			problems.push_back("\"" + clean_value(line, 40) + "\" is not a \"name = new name\" line.");
			continue;
		}
		const size_t longest = sec == kTxTournament ? ttext::kTextMax : kTextNameMax; // 5.10 B: a tournament text is a sentence
		if (right.size() > longest)
		{
			size_t cut = longest;
			while (cut > 0 && (static_cast<unsigned char>(right[cut]) & 0xC0) == 0x80)
				--cut; // not inside a UTF-8 character
			right.resize(cut);
			problems.push_back(left + ": the new " + (sec == kTxTournament ? "text" : "name") + " is longer than " + std::to_string(longest) + " characters - cut.");
		}
		out.lines[sec].push_back({ left, right });
	}
}

// ---- the game's own names: its text tables (Content\Binary\list\system.bin, txt_day1.bin, txt_update_*.bin: key +
// 12 languages) and character_list.bin (id, code, name key). Read from disk by addons.hpp; parsed here.
struct TextRecord { std::string key, text[12]; }; // text: jp, us, br, ns, fr, it, de, es, ru, ar, tw, kr (the file's order)
inline bool list_header(const uint8_t *d, size_t n, size_t &strings, size_t &count, size_t &size)
{
	if (n < 0x18)
		return false;
	uint64_t so = 0;
	memcpy(&so, d, 8);
	count = size_t(d[8]) | (size_t(d[9]) << 8);
	if (!count || so < 0x10 + count || so > n)
		return false;
	strings = size_t(so), size = (strings - 0x10) / count;
	return size >= 8;
}
inline std::string list_string(const uint8_t *d, size_t n, size_t strings, const uint8_t *field)
{
	uint64_t o = 0;
	memcpy(&o, field, 8);
	if (o < strings || o >= n)
		return {};
	const void *end = memchr(d + o, 0, n - size_t(o));
	return end ? std::string(reinterpret_cast<const char *>(d + o), static_cast<const char *>(end)) : std::string();
}
inline bool parse_text_table(const uint8_t *d, size_t n, std::vector<TextRecord> &out)
{
	size_t strings = 0, count = 0, size = 0;
	if (!list_header(d, n, strings, count, size) || size < 0x68)
		return false;
	for (size_t i = 0; i < count; ++i)
	{
		const uint8_t *r = d + 0x10 + i * size;
		TextRecord t;
		t.key = list_string(d, n, strings, r);
		if (t.key.empty())
			continue;
		for (int l = 0; l < 12; ++l)
			t.text[l] = list_string(d, n, strings, r + 8 + l * 8);
		out.push_back(std::move(t));
	}
	return true;
}
struct CharRecord { int id = -1; std::string code, name_key; };
inline bool parse_char_list(const uint8_t *d, size_t n, std::vector<CharRecord> &out)
{
	size_t strings = 0, count = 0, size = 0;
	if (!list_header(d, n, strings, count, size) || size < 0x38)
		return false;
	for (size_t i = 0; i < count; ++i)
	{
		const uint8_t *r = d + 0x10 + i * size;
		CharRecord c;
		c.id = r[0], c.code = list_string(d, n, strings, r + 8), c.name_key = list_string(d, n, strings, r + 0x30);
		if (!c.name_key.empty())
			out.push_back(std::move(c));
	}
	return true;
}
// the game's stage table (stage_list_console.bin): id (+0), art code (+0x10), name key (+0x28)
struct StageRecord { int id = -1; std::string code, name_key; };
inline bool parse_stage_list(const uint8_t *d, size_t n, std::vector<StageRecord> &out)
{
	size_t strings = 0, count = 0, size = 0;
	if (!list_header(d, n, strings, count, size) || size < 0x30)
		return false;
	for (size_t i = 0; i < count; ++i)
	{
		const uint8_t *r = d + 0x10 + i * size;
		StageRecord s;
		s.id = r[0], s.code = list_string(d, n, strings, r + 0x10), s.name_key = list_string(d, n, strings, r + 0x28);
		if (!s.name_key.empty())
			out.push_back(std::move(s));
	}
	return true;
}
// is this text key a NAME? 0 = a character's, 1 = a stage's, -1 = neither (never renamed: the author's "names only")
// (GameNames::build also takes every key the character / stage tables name)
inline int name_key_kind(const std::string &key)
{
	const auto digits = [](const std::string &s, size_t from) {
		if (from >= s.size())
			return false;
		for (size_t i = from; i < s.size(); ++i)
			if (s[i] < '0' || s[i] > '9')
				return false;
		return true;
	};
	if ((starts_with(key, "char_") && digits(key, 5)) || key.find("_chr_name_") != std::string::npos)
		return 0;
	// sel_stg00, DLC2_002_sel_stg25, S2_003_sel_stg26 ... (not the labels sel_stg_br01, sel_stg_data, sel_stg_sel)
	if (const size_t at = key.find("sel_stg"); (at != std::string::npos && digits(key, at + 7)) || key.find("_stagename_") != std::string::npos)
		return 1;
	return -1;
}
struct GameNames
{
	struct Entry
	{
		std::string key, english;
		int kind = -1, ch = -1;     // ch: the character's id (characters only; -1 = unknown) - the FIRST record that
		                            // names the key (Kazumi 26, not her boss form 27; Kuma 33; Panda 34; Heihachi 8)
		std::string code;           // that character's code (PAU, JUL ...): its name pictures are CS_CH_NAME_<code> ...
		std::vector<int> stages;    // the stage ids the game's stage table gives this name (stages only)
		std::vector<std::string> stage_codes; // ... and their art codes (00, 12a ...): the title is SS_ST_NAME_<code>
		bool caps = false;          // the game writes it in capitals - so is the new name
		std::set<std::string> norm; // its name in every language, as norm_name() gives it
	};
	std::vector<Entry> entries;
	bool ok = false;

	void build(const std::vector<TextRecord> &texts, const std::vector<CharRecord> &chars, const std::vector<StageRecord> &stages = {})
	{
		entries.clear();
		std::map<std::string, size_t> seen;
		std::map<std::string, int> listed; // the keys the game's own tables name
		for (const CharRecord &c : chars)
			listed[c.name_key] = 0;
		for (const StageRecord &s : stages)
			listed[s.name_key] = 1;
		for (const TextRecord &t : texts)
		{
			int kind = name_key_kind(t.key);
			if (const auto it = listed.find(t.key); it != listed.end())
				kind = it->second;
			if (kind < 0)
				continue;
			if (const auto it = seen.find(t.key); it != seen.end()) // the key again in a later table: its names count too
			{
				for (const std::string &s : t.text)
					if (const std::string nm = norm_name(s); !nm.empty())
						entries[it->second].norm.insert(nm);
				continue;
			}
			seen[t.key] = entries.size();
			Entry e;
			e.key = t.key, e.english = t.text[1], e.kind = kind;
			e.caps = !e.english.empty() && lower(e.english) != e.english && e.english.find_first_of("abcdefghijklmnopqrstuvwxyz") == std::string::npos;
			for (const std::string &s : t.text)
				if (const std::string nm = norm_name(s); !nm.empty())
					e.norm.insert(nm);
			if (kind == 0)
				for (const CharRecord &c : chars)
					if (c.name_key == t.key && e.ch < 0)
						e.ch = c.id, e.code = c.code;
			if (kind == 1)
				for (const StageRecord &s : stages)
					if (s.name_key == t.key)
						e.stages.push_back(s.id), e.stage_codes.push_back(s.code);
			entries.push_back(std::move(e));
		}
		// a second key of a character (ANNA and KUNIMITSU have two) gets the id of the one the character table names
		for (Entry &e : entries)
			if (e.kind == 0 && e.ch < 0)
				for (const Entry &o : entries)
					if (o.kind == 0 && o.ch >= 0 && o.english == e.english && e.ch < 0)
						e.ch = o.ch, e.code = o.code;
		ok = !entries.empty();
	}
	// a character by what a text file calls it: the game's name in any language, or the mod's own (DevilJin, Jack-7)
	int char_id(const std::string &name) const
	{
		const std::string nm = norm_name(name);
		for (const wnames::Char &c : wnames::kChars)
			if (nm == norm_name(c.file) || nm == norm_name(c.label))
				return c.id;
		for (const Entry &e : entries)
			if (e.kind == 0 && e.ch >= 0 && e.norm.count(nm))
				return e.ch;
		return -1;
	}
	std::vector<size_t> find(int kind, const std::string &name) const
	{
		std::vector<size_t> out;
		const std::string nm = norm_name(name);
		const int ch = kind == 0 ? char_id(name) : -1;
		for (size_t i = 0; i < entries.size(); ++i)
			if (entries[i].kind == kind && (entries[i].norm.count(nm) || (ch >= 0 && entries[i].ch == ch)))
				out.push_back(i);
		return out;
	}
};

// ---- every Text add-on that is switched on, in A-Z order -> what the game is told. The later add-on wins.
struct TextSource
{
	std::string pack;                                    // the add-on's name
	std::vector<std::pair<std::string, TextFile>> files; // language ("" = every language) + its lines
};
struct TextResult
{
	struct Renamed { std::string text; bool caps = false; size_t src = 0; std::string what; };
	std::map<std::string, Renamed> game;       // text key -> the new name
	std::map<std::string, Renamed> stage_mods; // norm_name(a [stages] left side that is no stage of the game) -> the new name
	std::map<int, std::pair<size_t, std::vector<std::string>>> ghosts; // character id -> (source, display names)
	std::map<std::string, Renamed> tournament; // Part B: the mod's own texts, by name (lower case)
	std::vector<std::vector<std::string>> lines, notes, problems; // per source: grey / orange / red (F1)
};
inline void resolve_text(const GameNames &g, const std::vector<TextSource> &src, const std::string &lang, TextResult &o)
{
	o = {};
	o.lines.resize(src.size()), o.notes.resize(src.size()), o.problems.resize(src.size());
	for (size_t s = 0; s < src.size(); ++s)
	{
		// this add-on's own lines: text.txt first, then the game's language (it wins inside the add-on)
		std::vector<std::pair<std::string, std::string>> use[kTxSections];
		std::set<std::string> other_langs;
		for (int pass = 0; pass < 2; ++pass)
			for (const auto &[fl, tf] : src[s].files)
			{
				if (pass == 0 && !fl.empty() && fl != lang)
					other_langs.insert(fl);
				if ((pass == 0) != fl.empty() || (pass == 1 && fl != lang))
					continue;
				for (int k = 0; k < kTxSections; ++k)
					use[k].insert(use[k].end(), tf.lines[k].begin(), tf.lines[k].end());
			}
		// the F1 summary lines: the first few of each kind, then "and N more"
		constexpr int kShow = 6;
		std::string shown[kTxSections], shown_mods;
		int count[kTxSections] = {}, count_mods = 0;
		const auto show = [&](int k, const std::string &what) {
			if (count[k]++ < kShow)
				shown[k] += (shown[k].empty() ? "" : ", ") + what;
		};
		const auto more = [&](const std::string &s, int n) { return n > kShow ? s + " ... and " + std::to_string(n - kShow) + " more" : s; };
		const auto put = [&](std::map<std::string, TextResult::Renamed> &m, const std::string &key, const std::string &text, bool caps, const std::string &what) {
			if (auto it = m.find(key); it != m.end() && it->second.src != s)
				o.notes[it->second.src].push_back(it->second.what + ": the add-on \"" + src[s].pack + "\" renames it too and comes later (A-Z), so its name is used.");
			m[key] = { text, caps, s, what };
		};
		if (!g.ok && (!use[kTxCharacters].empty() || !use[kTxStages].empty()))
			o.problems[s].push_back("The game's own name tables could not be read - character and stage names are not changed.");
		for (int k : { int(kTxCharacters), int(kTxStages) })
			for (const auto &[left, right] : use[k])
			{
				const std::vector<size_t> hit = g.ok ? g.find(k == kTxCharacters ? 0 : 1, left) : std::vector<size_t>();
				if (!g.ok)
					continue;
				if (hit.empty() && k == kTxCharacters)
				{
					o.problems[s].push_back("\"" + left + "\" is not a character's name - not used.");
					continue;
				}
				if (hit.empty()) // perhaps a stage mod's name (the Custom Stage Framework knows; the text hook asks us)
				{
					put(o.stage_mods, norm_name(left), right, true, left);
					if (count_mods++ < kShow)
						shown_mods += (shown_mods.empty() ? "" : ", ") + left + " -> " + right;
					continue;
				}
				for (size_t i : hit)
					put(o.game, g.entries[i].key, right, g.entries[i].caps, left);
				show(k, left + " -> " + right);
			}
		std::map<int, std::vector<std::string>> mine;
		std::vector<int> order;
		for (const auto &[left, right] : use[kTxGhosts])
		{
			const int ch = g.char_id(left);
			if (ch < 0)
			{
				o.problems[s].push_back("[ghosts] \"" + left + "\" is not a character's name - not used.");
				continue;
			}
			if (!mine.count(ch))
				order.push_back(ch);
			if (std::find(mine[ch].begin(), mine[ch].end(), right) == mine[ch].end())
				mine[ch].push_back(right);
		}
		for (int ch : order)
		{
			const wnames::Char *c = wnames::by_id(ch);
			const std::string who = c ? c->label : "character " + std::to_string(ch);
			if (auto it = o.ghosts.find(ch); it != o.ghosts.end() && it->second.first != s)
				o.notes[it->second.first].push_back("Ghost names for " + who + ": the add-on \"" + src[s].pack + "\" has some too and comes later (A-Z), so its names are used.");
			o.ghosts[ch] = { s, mine[ch] };
			std::string names;
			for (size_t i = 0; i < mine[ch].size() && i < 3; ++i)
				names += (names.empty() ? "" : " / ") + mine[ch][i];
			if (mine[ch].size() > 3)
				names += " / +" + std::to_string(mine[ch].size() - 3);
			show(kTxGhosts, who + " = " + names);
		}
		// 5.10 Part B: the Ghost Tournament's own texts, by the names of tourney_text.hpp
		size_t ntour = 0;
		for (const auto &[left, right] : use[kTxTournament])
		{
			const std::string key = lower(left);
			const ttext::Item *item = ttext::find(key);
			if (!item)
			{
				o.problems[s].push_back("[tournament] \"" + left + "\" is not one of the Ghost Tournament's texts (the guide lists their names) - not used.");
				continue;
			}
			if (const unsigned miss = ttext::placeholders(item->english) & ~ttext::placeholders(right))
			{
				std::string l;
				for (int n = 0; n < 9; ++n)
					if (miss >> n & 1)
						l += (l.empty() ? "{" : ", {") + std::to_string(n + 1) + "}";
				o.notes[s].push_back("[tournament] " + left + ": the new text leaves out " + l + " - the English text is \"" + item->english + "\".");
			}
			put(o.tournament, key, right, false, left);
			++ntour;
		}
		if (!shown[kTxCharacters].empty())
			o.lines[s].push_back("Characters: " + more(shown[kTxCharacters], count[kTxCharacters]));
		if (!shown[kTxStages].empty())
			o.lines[s].push_back("Stages: " + more(shown[kTxStages], count[kTxStages]));
		if (!shown_mods.empty()) // no stage of the game by that name: a stage mod's name (a typing mistake ends up here too)
			o.lines[s].push_back("Stage mods, when one of that name is installed: " + more(shown_mods, count_mods));
		if (!shown[kTxGhosts].empty())
			o.lines[s].push_back("Ghost names: " + more(shown[kTxGhosts], count[kTxGhosts]));
		if (ntour)
			o.lines[s].push_back("Ghost Tournament texts: " + std::to_string(ntour) + " of " + std::to_string(std::size(ttext::kItems)));
		if (!other_langs.empty())
		{
			std::string l;
			for (const std::string &x : other_langs)
				l += (l.empty() ? "" : ", ") + x;
			o.lines[s].push_back("Also has text for other game languages (" + l + ") - used when the game is set to one of them.");
		}
	}
}

// 5.10 Part C: the game shows most names as PICTURES, one set per character code / stage art code. The pictures a set
// of renamed game names needs (addons_names.hpp draws them): kind 0 = a character (CS_CH_NAME_<code>,
// HUD_CH_NAME_L_<code>, HUD_CH_NAME_R_<code>), kind 1 = a stage (SS_ST_NAME_<code>). In code order, one per code.
struct NamePic
{
	int kind = 0;
	std::string code, text; // text: the new name as written ("" = not renamed: only a maker's own picture)
	// a maker's own picture in place of the drawn one (resolve_name_images): its file (UTF-8 path) and a stamp of
	// it (size, time). img = the Character Select picture / the stage's title; img_bar = the lifebar picture.
	std::string img, img_stamp, img_bar, img_bar_stamp;
};
// a character name's picture code: the character's code - but Lee's pictures are numbered (LEE_1 = Lee, LEE_2 =
// Violet, whose name is a text of the game's with no character record of its own)
inline std::string char_picture_code(const GameNames::Entry &e)
{
	if (e.code == "LEE")
		return "LEE_1";
	if (e.code.empty() && e.key == "char_32")
		return "LEE_2";
	return e.code;
}
inline std::vector<NamePic> name_pictures(const GameNames &g, const std::map<std::string, TextResult::Renamed> &game)
{
	std::map<std::pair<int, std::string>, std::string> m;
	for (const GameNames::Entry &e : g.entries)
	{
		const auto it = game.find(e.key);
		if (it == game.end())
			continue;
		if (e.kind == 0)
		{
			if (const std::string c = char_picture_code(e); !c.empty())
				m[{ 0, c }] = it->second.text;
		}
		else if (e.kind == 1)
			for (const std::string &c : e.stage_codes)
				if (!c.empty())
					m[{ 1, c }] = it->second.text;
	}
	std::vector<NamePic> out;
	for (const auto &[k, text] : m)
		out.push_back({ k.first, k.second, text });
	return out;
}
// 5.10 Part C, second half (author 2026-12-05: "that naming is fine with me"): a maker's OWN name pictures - PNG
// files of a Text add-on, named after the game's name of the character / stage as the left sides of text.txt are:
//   select_<Character>.png   920x112  the big name on Character Select
//   lifebar_<Character>.png  380x52   the lifebar name (one file: the mod puts it left for P1, right for P2)
//   title_<Stage>.png        872x104  the Stage Select title (a name that is no stage of the game = a stage mod's)
// A picture wins over the drawn one; a character / stage needs no text line to get one.
struct NameImage
{
	int what = 0; // 0 select_, 1 lifebar_, 2 title_
	std::string name, path, stamp;
};
inline constexpr const char *kImagePrefix[3] = { "select_", "lifebar_", "title_" };
// file: as written, no folder
inline bool name_image_file(const std::string &file, int &what, std::string &name)
{
	const std::string low = lower(file);
	if (!ends_with(low, ".png"))
		return false;
	for (int i = 0; i < 3; ++i)
	{
		const size_t n = strlen(kImagePrefix[i]);
		if (starts_with(low, kImagePrefix[i]) && low.size() > n + 4)
			return what = i, name = file.substr(n, file.size() - n - 4), true;
	}
	return false;
}
struct ImageSource
{
	std::string pack;
	std::vector<NameImage> files;
};
struct ImageResult
{
	std::map<std::string, NameImage> stage_mods; // norm_name(a title_ name that is no stage of the game) -> the picture
	std::vector<std::vector<std::string>> lines, notes, problems; // per source: grey / orange / red (F1)
	std::vector<bool> used;                      // per source: a picture of its is in use
};
// the add-ons' own pictures into the picture jobs (pics: name_pictures' result - comes back with the pictures set
// and with jobs for names that are not renamed). Sources in list order: the later add-on's picture wins.
inline void resolve_name_images(const GameNames &g, const std::vector<ImageSource> &src, std::vector<NamePic> &pics, ImageResult &o)
{
	o = {};
	o.lines.resize(src.size()), o.notes.resize(src.size()), o.problems.resize(src.size()), o.used.assign(src.size(), false);
	std::map<std::pair<int, std::string>, NamePic> m;
	for (const NamePic &p : pics)
		m[{ p.kind, p.code }] = p;
	std::map<std::string, std::pair<size_t, std::string>> owner; // what is replaced -> (source, its file name)
	for (size_t s = 0; s < src.size(); ++s)
	{
		std::vector<std::string> ok;
		for (const NameImage &f : src[s].files)
		{
			const std::string fname = std::string(kImagePrefix[f.what]) + f.name + ".png";
			std::vector<std::string> keys;
			if (f.what == 2)
			{
				const std::vector<size_t> ids = g.find(1, f.name);
				std::set<std::string> codes;
				for (size_t i : ids)
					for (const std::string &c : g.entries[i].stage_codes)
						if (!c.empty())
							codes.insert(c);
				const std::string nm = norm_name(f.name);
				if (ids.empty() && !nm.empty())
					o.stage_mods[nm] = f, keys.push_back("mod " + nm);
				else if (codes.empty())
				{
					o.problems[s].push_back(fname + ": the game has no title picture for \"" + f.name + "\" - not used.");
					continue;
				}
				for (const std::string &c : codes)
				{
					NamePic &p = m[{ 1, c }];
					p.kind = 1, p.code = c, p.img = f.path, p.img_stamp = f.stamp;
					keys.push_back("1 " + c);
				}
			}
			else
			{
				std::set<std::string> codes;
				for (size_t i : g.find(0, f.name))
					if (const std::string c = char_picture_code(g.entries[i]); !c.empty())
						codes.insert(c);
				if (codes.empty())
				{
					o.problems[s].push_back(fname + ": \"" + f.name + "\" is not a character of the game - not used.");
					continue;
				}
				for (const std::string &c : codes)
				{
					NamePic &p = m[{ 0, c }];
					p.kind = 0, p.code = c;
					(f.what == 0 ? p.img : p.img_bar) = f.path, (f.what == 0 ? p.img_stamp : p.img_bar_stamp) = f.stamp;
					keys.push_back(std::string(f.what == 0 ? "s " : "b ") + c);
				}
			}
			for (const std::string &k : keys)
			{
				if (const auto it = owner.find(k); it != owner.end() && it->second.first != s)
				{
					const std::string note = it->second.second + ": \"" + src[s].pack + "\" has a picture for the same name - that one is used.";
					std::vector<std::string> &n = o.notes[it->second.first];
					if (std::find(n.begin(), n.end(), note) == n.end())
						n.push_back(note);
				}
				owner[k] = { s, fname };
			}
			ok.push_back(fname);
		}
		if (!ok.empty())
		{
			std::string l = ok.size() == 1 ? "Own name picture: " : "Own name pictures: ";
			for (size_t i = 0; i < ok.size() && i < 6; ++i)
				l += (i ? ", " : "") + ok[i];
			if (ok.size() > 6)
				l += " ... and " + std::to_string(ok.size() - 6) + " more";
			o.lines[s].push_back(l);
		}
	}
	for (const auto &[k, who] : owner)
		o.used[who.first] = true;
	pics.clear();
	for (const auto &[k, p] : m)
		pics.push_back(p);
}
// a loose file of an add-on by its path relative to the add-on's folder ('/' or '\'); paks are judged by their
// index (tally_pak), every other file here. kNone = says nothing (readme, pack.txt, pictures elsewhere ...)
inline int kind_of_file(const std::string &rel_in)
{
	std::string rel = lower(rel_in);
	std::replace(rel.begin(), rel.end(), '\\', '/');
	const std::string file = rel.substr(rel.find_last_of('/') + 1);
	const std::string dirs = "/" + rel.substr(0, rel.size() - file.size()); // "/a/b/"
	if (ends_with(file, ".dll") || ends_with(file, ".asi"))
		return kPlugins;
	if (preset_file(file))
		return kPresets;
	if (WarmupFile w; warmup_file(file, w) && w.ch >= 0)
		return kWarmups; // body and hand files alike (inspect counts the bodies)
	if (std::string lang; text_file(file, lang))
		return kText;
	if (file == "ghost_players.txt" || dirs.find("/tournament/") != std::string::npos)
		return kTournament;
	// 5.10 C: a maker's own name picture (not in a Ghost Tournament's picture folders: those are usernames)
	if (int what; name_image_file(file, what, rel) && dirs.find("/pictures/") == std::string::npos && dirs.find("/winner/") == std::string::npos)
		return kText;
	if (ends_with(file, ".t7p") || combo_data(file) != kNotCombo)
		return kGhostData;
	return kNone; // walls.txt (stage wall maps) included: not an add-on type (author 2026-12-05)
}

struct PakTally
{
	int n[kKinds] = {};
	int ui_images = 0; // of n[kHud]: UI_common/Texture2D/... (costume thumbnails and other replaced pictures)
	int lifebar = 0;   // of n[kHud]: the fight lifebar's pictures (ReplaceImages/HUD_GAU_LIFE*) or movie (SW_UI_HUD_Gauge)
	int stage = 0;     // Maps/stgNN_*.umap
	int files = 0;
};

// one file of a pak's index ("../../../TekkenGame/Content/Character/Item/...")
inline void tally_pak_entry(PakTally &t, const std::string &name_in)
{
	std::string name = lower(name_in);
	std::replace(name.begin(), name.end(), '\\', '/');
	++t.files;
	const size_t c = name.find("/content/");
	if (c == std::string::npos)
		return; // stray files some paks carry
	const std::string rest = name.substr(c + 9);
	if (starts_with(rest, "maps/stg") && ends_with(rest, ".umap"))
		++t.stage;
	else if (starts_with(rest, "character/"))
		++t.n[kCostumes];
	else if (starts_with(rest, "wwiseaudio/") || starts_with(rest, "sound/") || ends_with(rest, ".wem") || ends_with(rest, ".bnk"))
		++t.n[kSound];
	else if (starts_with(rest, "ui_") || starts_with(rest, "ui/"))
	{
		++t.n[kHud];
		if (starts_with(rest, "ui_common/texture2d/replaceimages/hud_gau_life") || starts_with(rest, "ui_common/flash/sw_ui_hud_gauge/"))
			++t.lifebar;
		else if (starts_with(rest, "ui_common/texture2d/"))
			++t.ui_images;
	}
	else if (starts_with(rest, "modders/"))
		; // a modder's own asset folder: what uses it decides
	else
		++t.n[kOtherFiles];
}

// a pak's kind: costumes before sound before HUD before the rest (a costume pak brings thumbnails, never the other
// way round). `also` gets what else it changes. A pak with stage levels is a stage mod: is_stage, kind kNone.
inline int pak_kind(const PakTally &t, std::vector<int> *also = nullptr, bool *is_stage = nullptr)
{
	if (is_stage)
		*is_stage = t.stage > 0;
	if (t.stage > 0)
		return kNone;
	int has[kKinds] = {};
	has[kCostumes] = t.n[kCostumes], has[kSound] = t.n[kSound], has[kOtherFiles] = t.n[kOtherFiles];
	has[kHud] = t.n[kCostumes] ? t.n[kHud] - t.ui_images - t.lifebar : t.n[kHud];
	if (t.lifebar && !t.n[kCostumes])
		has[kLifebars] = t.lifebar, has[kHud] = 0; // a lifebar's other HUD files (timer, names, messages) belong to it
	const int order[] = { kCostumes, kSound, kLifebars, kHud, kOtherFiles };
	int main = kOtherFiles;
	for (int k : order)
		if (has[k] > 0)
		{
			main = k;
			break;
		}
	if (also)
		for (int k : order)
			if (k != main && has[k] > 0)
				also->push_back(k);
	return main;
}

// the whole add-on. files[k] = how many of its files (a pak = one file of its pak_kind) say kind k; extra[k] = kinds
// only "also" touched (a pak's other contents).
struct Tally
{
	int files[kKinds] = {};
	bool extra[kKinds] = {};
	int stage_paks = 0;
};

struct Verdict
{
	int kind = kNone;      // the F1 sub-section; kNone = not loaded (see `note`)
	std::vector<int> also; // "also contains"
	std::string note;      // why it is not loaded, or a remark for a loaded one
};

inline Verdict decide(const Tally &t, const Manifest &m)
{
	Verdict v;
	bool any = false;
	for (int k = 0; k < kKinds; ++k)
		any = any || t.files[k] > 0;
	if (!any)
	{
		v.note = t.stage_paks ? "This is a stage mod: put it in the \"Custom Stage Framework\" folder next to the game's exe instead."
			: "Nothing in it that T7 Single Player Expansion knows how to use.";
		return v;
	}
	if (t.stage_paks)
		v.note = "Its stage pak is not loaded from here: stage mods belong in the \"Custom Stage Framework\" folder.";
	// the main kind: pack.txt's first type that the contents back up; else a plugin when there is one (it is the
	// add-on, the rest its data); else what most files say (ties: the sub-sections' order)
	for (int k : m.kinds)
		if (v.kind == kNone && t.files[k] > 0)
			v.kind = k;
		else if (v.kind == kNone && k == kHud && t.files[kLifebars] > 0) // "HUD" for a lifebar: a lifebar is a HUD
			v.kind = kLifebars;
	if (v.kind == kNone && t.files[kPlugins] > 0)
		v.kind = kPlugins;
	if (v.kind == kNone)
		for (int k = 0; k < kKinds; ++k)
			if (t.files[k] > 0 && (v.kind == kNone || t.files[k] > t.files[v.kind]))
				v.kind = k;
	for (int k = 0; k < kKinds; ++k)
		if (k != v.kind && (t.files[k] > 0 || t.extra[k]))
			v.also.push_back(k);
	return v;
}

// pack.txt types the contents do not back up -> a red line each
inline void check_manifest_kinds(const Tally &t, Manifest &m)
{
	for (int k : m.kinds)
		if (t.files[k] == 0 && !t.extra[k] && !(k == kHud && t.files[kLifebars] > 0))
			m.problems.push_back(std::string("pack.txt says \"") + kind_name(k) + "\", but nothing of that type was found in it.");
}

// ---------------------------------------------------------------- names
// an ini key from a file name: = ; [ ] and control characters cannot be part of a key
// The examples that ship with the mod (author 2026-12-05): !ADD-ONs\!!EXAMPLE_ADD-ONS is a reference for add-on makers,
// never an add-on - the scan skips it (only at the top of !ADD-ONs; any letter case). A maker copies an example up
// one level to try it.
inline constexpr const wchar_t *kExamplesFolder = L"!!EXAMPLE_ADD-ONS";
inline bool is_examples_folder(const std::wstring &name) { return _wcsicmp(name.c_str(), kExamplesFolder) == 0; }
inline std::wstring ini_key(std::wstring name)
{
	for (wchar_t &c : name)
		if (c == L'=' || c == L';' || c == L'[' || c == L']' || c < 0x20)
			c = L'_';
	return name;
}

// a path inside a zip -> a safe relative path with '\' ("" = refuse the entry): no drive, no absolute path, no "."
// or ".." step, nothing Windows would rename (trailing dot / space, device names, characters it forbids)
inline std::wstring safe_rel(std::wstring name)
{
	std::replace(name.begin(), name.end(), L'/', L'\\');
	while (!name.empty() && name.back() == L'\\')
		name.pop_back(); // a folder entry
	if (name.empty() || name.size() > 240 || name.front() == L'\\')
		return {};
	size_t pos = 0;
	while (pos <= name.size())
	{
		size_t end = name.find(L'\\', pos);
		if (end == std::wstring::npos)
			end = name.size();
		const std::wstring step = name.substr(pos, end - pos);
		pos = end + 1;
		if (step.empty() || step == L"." || step == L".." || step.back() == L'.' || step.back() == L' ')
			return {};
		for (wchar_t c : step)
			if (c < 0x20 || wcschr(L"<>:\"|?*", c))
				return {};
		std::wstring base = step.substr(0, step.find(L'.'));
		for (wchar_t &c : base)
			if (c >= L'a' && c <= L'z')
				c = wchar_t(c - L'a' + L'A');
		static const wchar_t *const devices[] = { L"CON", L"PRN", L"AUX", L"NUL", L"COM1", L"COM2", L"COM3", L"COM4", L"COM5",
			L"COM6", L"COM7", L"COM8", L"COM9", L"LPT1", L"LPT2", L"LPT3", L"LPT4", L"LPT5", L"LPT6", L"LPT7", L"LPT8", L"LPT9" };
		for (const wchar_t *d : devices)
			if (base == d)
				return {};
	}
	return name;
}

// ---------------------------------------------------------------- zip (read only; stored + deflate, no zip64, no
// encryption). Works on the whole file in memory (addons.hpp maps the file).
struct ZipEntry
{
	std::string name;   // as stored (UTF-8 when `utf8`, else the packer's code page)
	bool utf8 = false;
	bool dir = false;
	uint16_t method = 0; // 0 stored, 8 deflate
	uint32_t crc = 0;
	uint64_t csize = 0, usize = 0, local = 0; // sizes, offset of the local header
};

inline uint32_t crc32(const uint8_t *p, size_t n, uint32_t crc = 0)
{
	static uint32_t table[256];
	static bool made = false;
	if (!made)
	{
		for (uint32_t i = 0; i < 256; ++i)
		{
			uint32_t c = i;
			for (int k = 0; k < 8; ++k)
				c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
			table[i] = c;
		}
		made = true;
	}
	crc = ~crc;
	for (size_t i = 0; i < n; ++i)
		crc = table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
	return ~crc;
}

inline uint16_t rd16(const uint8_t *p) { return uint16_t(p[0] | (p[1] << 8)); }
inline uint32_t rd32(const uint8_t *p) { return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24); }

// the central directory. false + err when the file is not a zip this reader can use.
inline bool zip_list(const uint8_t *d, size_t n, std::vector<ZipEntry> &out, std::string &err)
{
	if (n < 22)
		return err = "not a zip file", false;
	size_t eocd = std::string::npos;
	for (size_t i = n - 22;; --i) // the end record, searched back over a comment of up to 64 KB
	{
		if (rd32(d + i) == 0x06054B50 && i + 22 + rd16(d + i + 20) <= n)
		{
			eocd = i;
			break;
		}
		if (i == 0 || n - 22 - i >= 0x10000)
			break;
	}
	if (eocd == std::string::npos)
		return err = "not a zip file (no end record)", false;
	const uint32_t count = rd16(d + eocd + 10), cd_size = rd32(d + eocd + 12), cd_off = rd32(d + eocd + 16);
	if (rd16(d + eocd + 4) != 0 || rd16(d + eocd + 8) != count)
		return err = "a zip in several parts is not supported", false;
	if (count == 0xFFFF || cd_size == 0xFFFFFFFF || cd_off == 0xFFFFFFFF)
		return err = "this zip is too large (zip64) - unpack it to a folder instead", false;
	if (uint64_t(cd_off) + cd_size > eocd)
		return err = "damaged zip (its file list is cut off)", false;
	size_t p = cd_off;
	for (uint32_t i = 0; i < count; ++i)
	{
		if (p + 46 > cd_off + size_t(cd_size) || rd32(d + p) != 0x02014B50)
			return err = "damaged zip (bad file list)", false;
		const uint16_t flags = rd16(d + p + 8), nlen = rd16(d + p + 28), xlen = rd16(d + p + 30), clen = rd16(d + p + 32);
		if (p + 46 + size_t(nlen) + xlen + clen > cd_off + size_t(cd_size))
			return err = "damaged zip (bad file list)", false;
		ZipEntry e;
		e.name.assign(reinterpret_cast<const char *>(d + p + 46), nlen);
		e.utf8 = (flags & 0x800) != 0;
		e.method = rd16(d + p + 10);
		e.crc = rd32(d + p + 16);
		e.csize = rd32(d + p + 20), e.usize = rd32(d + p + 24), e.local = rd32(d + p + 42);
		e.dir = !e.name.empty() && (e.name.back() == '/' || e.name.back() == '\\');
		if (e.csize == 0xFFFFFFFF || e.usize == 0xFFFFFFFF || e.local == 0xFFFFFFFF)
			return err = "this zip is too large (zip64) - unpack it to a folder instead", false;
		if (flags & 1)
			return err = "this zip is password-protected", false;
		if (!e.dir && e.method != 0 && e.method != 8)
			return err = "this zip uses a compression method that is not supported (" + std::to_string(e.method) + ") - unpack it to a folder instead", false;
		out.push_back(std::move(e));
		p += 46 + size_t(nlen) + xlen + clen;
	}
	return true;
}

// one file's bytes into dst (e.usize bytes). false = damaged.
inline bool zip_extract(const uint8_t *d, size_t n, const ZipEntry &e, uint8_t *dst)
{
	if (e.local + 30 > n || rd32(d + e.local) != 0x04034B50)
		return false;
	const uint64_t data = e.local + 30 + rd16(d + e.local + 26) + rd16(d + e.local + 28);
	if (data + e.csize > n)
		return false;
	if (e.method == 0)
	{
		if (e.csize != e.usize)
			return false;
		if (e.usize)
			memcpy(dst, d + data, size_t(e.usize));
	}
	else if (e.usize)
	{
		stlay::Inflate z{ d + data, size_t(e.csize), 0, dst, size_t(e.usize) };
		if (!z.run() || z.outpos != e.usize)
			return false;
	}
	return crc32(dst, size_t(e.usize)) == e.crc;
}

// ---------------------------------------------------------------- 5.3: pak orders and clashes
// An add-on's pak is mounted by us at an order ABOVE ~Mods (its "_P" paks sit at 103) and BELOW the Custom Stage
// Framework's stage paks (1000+): 200, 203, 206, ... in list order - add-ons A-Z, an add-on's paks A-Z - so of two
// add-ons with the same file the LATER one in the alphabet wins (author 2026-12-05: the ~Mods convention). A mounted
// pak keeps its order for the session (there is no unmount); a pak that turns up later gets a free order between its
// neighbours', or - when there is none - one above all the others (it then wins until the next game start; the F1
// clash lines always name the real winner).
constexpr int kPakOrderFirst = 200, kPakOrderStep = 3, kPakOrderLow = 120, kPakOrderEnd = 1000;
// seq = the paks in list order (a key per pak); have = the orders given so far this session (grows). 0 = no order left.
inline std::vector<int> assign_orders(const std::vector<std::string> &seq, std::map<std::string, int> &have)
{
	std::vector<int> out(seq.size(), 0);
	const bool first = have.empty();
	std::set<int> used;
	for (const auto &[k, o] : have)
		used.insert(o);
	for (size_t i = 0; i < seq.size(); ++i)
		if (const auto it = have.find(seq[i]); it != have.end())
			out[i] = it->second;
	for (size_t i = 0; i < seq.size(); ++i)
	{
		if (out[i])
			continue;
		int o = 0;
		if (first)
			o = kPakOrderFirst + kPakOrderStep * int(i);
		else
		{
			int lo = kPakOrderLow - 1, hi = kPakOrderEnd;
			for (size_t j = i; j-- > 0;)
				if (out[j])
				{
					lo = out[j];
					break;
				}
			for (size_t j = i + 1; j < seq.size(); ++j)
				if (out[j])
				{
					hi = out[j];
					break;
				}
			for (int c = lo + 1; c < hi && !o; ++c)
				if (!used.count(c))
					o = c;
			if (!o)
				o = (used.empty() ? kPakOrderFirst : *used.rbegin() + kPakOrderStep);
		}
		if (o >= kPakOrderEnd || used.count(o))
			continue; // no order left: this pak is not mounted
		out[i] = o, used.insert(o), have[seq[i]] = o;
	}
	return out;
}

// which add-ons change the same game files: per add-on, per OTHER add-on, how many shared files it wins / loses
// (the pak with the highest order answers). files = full names (mount point + name), compared without case.
struct PakFiles
{
	int addon = 0;
	int order = 0;
	const std::vector<std::string> *files = nullptr;
};
struct Clash
{
	int won = 0, lost = 0;
};
inline std::map<int, std::map<int, Clash>> pak_clashes(const std::vector<PakFiles> &paks)
{
	std::map<std::string, std::map<int, int>> owners; // file -> add-on -> its best order
	for (const PakFiles &p : paks)
		if (p.files)
			for (const std::string &f : *p.files)
			{
				int &o = owners[lower(f)][p.addon];
				o = (std::max)(o, p.order);
			}
	std::map<int, std::map<int, Clash>> out;
	for (const auto &[file, by] : owners)
	{
		if (by.size() < 2)
			continue;
		int win = -1, best = -1;
		for (const auto &[a, o] : by)
			if (o > best)
				best = o, win = a;
		for (const auto &[a, o] : by)
			if (a != win)
				++out[a][win].lost, ++out[win][a].won;
	}
	return out;
}

// ---------------------------------------------------------------- 5.4: is this file one of OUR plugins?
// Read from the FILE's bytes, without loading it (loading runs its code): a 64-bit DLL that exports `name`.
enum Pe { kPeOk = 0, kPeNotProgram, kPeNot64, kPeNotDll, kPeNoExport };
inline int pe_exports(const uint8_t *d, size_t n, const char *name)
{
	auto u16 = [&](size_t o) -> uint32_t { return o + 2 <= n ? uint32_t(d[o] | d[o + 1] << 8) : 0; };
	auto u32 = [&](size_t o) -> uint32_t { return o + 4 <= n ? uint32_t(d[o]) | uint32_t(d[o + 1]) << 8 | uint32_t(d[o + 2]) << 16 | uint32_t(d[o + 3]) << 24 : 0; };
	if (n < 0x40 || d[0] != 'M' || d[1] != 'Z')
		return kPeNotProgram;
	const size_t pe = u32(0x3C);
	if (pe + 24 > n || u32(pe) != 0x00004550)
		return kPeNotProgram;
	const uint32_t machine = u16(pe + 4), nsec = u16(pe + 6), optsize = u16(pe + 20), chars = u16(pe + 22);
	const size_t opt = pe + 24;
	if (machine != 0x8664 || u16(opt) != 0x20B)
		return kPeNot64;
	if (!(chars & 0x2000))
		return kPeNotDll;
	const size_t sec = opt + optsize;
	if (optsize < 112 + 8 || sec + size_t(nsec) * 40 > n || nsec > 96)
		return kPeNotProgram;
	if (u32(opt + 108) < 1) // NumberOfRvaAndSizes: no export directory
		return kPeNoExport;
	const uint32_t exp_rva = u32(opt + 112), exp_size = u32(opt + 116);
	if (!exp_rva || !exp_size)
		return kPeNoExport;
	// a position in memory -> its place in the file
	auto at = [&](uint32_t rva, size_t need) -> size_t {
		for (uint32_t i = 0; i < nsec; ++i)
		{
			const size_t s = sec + size_t(i) * 40;
			const uint32_t va = u32(s + 12), raw_size = u32(s + 16), raw = u32(s + 20);
			if (rva >= va && uint64_t(rva) - va + need <= raw_size && uint64_t(raw) + (rva - va) + need <= n)
				return size_t(raw) + (rva - va);
		}
		return 0;
	};
	const size_t ed = at(exp_rva, 40);
	if (!ed)
		return kPeNoExport;
	const uint32_t names = u32(ed + 24), names_rva = u32(ed + 32);
	if (names > 65536)
		return kPeNoExport;
	const size_t want = strlen(name);
	for (uint32_t i = 0; i < names; ++i)
	{
		const size_t slot = at(names_rva + i * 4, 4);
		if (!slot)
			return kPeNoExport;
		const size_t s = at(u32(slot), want + 1);
		if (s && memcmp(d + s, name, want + 1) == 0)
			return kPeOk;
	}
	return kPeNoExport;
}

} // namespace addc
