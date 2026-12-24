// v2.0 W6 6a step 2 (2026-12-06): the secret boss trigger - the rules only, no game access (unit test:
// tests/secret_test.cpp). Design doc section 3 + the author's answers (plan file, W6 section, answers 4 and 13):
//  - five CONSECUTIVE plain Ghost Battle wins; the fifth must have at least 1 Perfect round and no round lost
//    (author 2026-12-06: was 2 Perfects - too difficult);
//  - a match only counts under allowed settings: Health modifier >= 90 %, more than 1 round to win, no Ghost AI value
//    easier than the "Medium Challenge" preset's. A win under other settings is NOT counted and resets nothing;
//  - a loss or a draw puts the streak back to 0; so does a fifth win that misses the Perfect rule (author 2026-12-06);
//  - a hint may show on every 5th match (50 %; author 2026-12-13, was 10 %).
// The boss's name is never written to files a player reads (progress.txt, the log, the docs): author 2026-12-06.
#pragma once
#include <string>

namespace secretc {

// the Ghost AI values that decide "below Medium Challenge" (brain.hpp AiValues / Settings)
struct Ai
{
	bool on = true;      // the Ghost AI plays the opponent at all
	int reaction = 0;    // frames - HIGHER is easier
	int read = 0, guard = 0, decision = 0, adapt = 0, throw_break = 0, punish = 0, combo = 0; // LOWER is easier
	bool walls = true, timers = true;
};
struct Rules
{
	int health_pct = 100; // Game Modifiers > Health
	int rounds_to_win = 2;
	Ai ai;
};

// "" = the match may count; else why not (for the log)
inline std::string disallowed(const Rules &r, const Ai &medium)
{
	if (r.health_pct < 90)
		return "Health modifier " + std::to_string(r.health_pct) + "% is below 90%";
	if (r.rounds_to_win <= 1)
		return "1 round to win";
	const Ai &a = r.ai;
	if (!a.on)
		return "the Ghost AI is off";
	const char *what = a.reaction > medium.reaction ? "Reaction" : a.read < medium.read ? "Input Reading"
		: a.guard < medium.guard ? "Guard" : a.decision < medium.decision ? "Decision" : a.adapt < medium.adapt ? "Adaptation"
		: a.throw_break < medium.throw_break ? "Throw Break" : a.punish < medium.punish ? "Punishment" : a.combo < medium.combo ? "Combos"
		: (!a.walls && medium.walls) ? "Wall Awareness" : (!a.timers && medium.timers) ? "Timer Awareness" : nullptr;
	return what ? std::string("Ghost AI below Medium Challenge (") + what + ")" : std::string();
}

struct State { int streak = 0, matches = 0, wins = 0; }; // progress.txt: secret_streak / secret_matches / secret_wins
struct Match
{
	int mine = 0, theirs = 0; // rounds won
	int my_perfects = 0;      // rounds the player won at full health
	bool allowed = true;      // the settings rules held for the whole match
	bool force = false;       // dev: this win triggers whatever the streak
};
enum Outcome { kLost, kNotCounted, kCounted, kMissed, kTriggered };
struct Result { Outcome what = kLost; bool hint = false; };

constexpr int kNeed = 5, kPerfects = 1, kHintEvery = 5, kHintChance = 50;

// one finished plain Ghost Battle match. roll = 0..99 (the hint's chance)
inline Result on_match(State &s, const Match &m, int roll)
{
	Result r;
	++s.matches;
	r.hint = s.matches % kHintEvery == 0 && roll < kHintChance;
	if (m.mine <= m.theirs)
		return s.streak = 0, r.what = kLost, r;
	if (m.force)
		return s.streak = 0, r.what = kTriggered, r.hint = false, r;
	if (!m.allowed)
		return r.what = kNotCounted, r;
	if (s.streak < kNeed - 1)
		return ++s.streak, r.what = kCounted, r;
	// the fifth match
	s.streak = 0;
	if (m.my_perfects >= kPerfects && m.theirs == 0)
		return r.what = kTriggered, r.hint = false, r;
	return r.what = kMissed, r;
}

// the hints (design doc; shown as written)
inline constexpr const char *kHints[] = {
	"The Final Step is to achieve one Perfect without losing.", // author 2026-12-24 (was "One perfect without losing is the final step."; before 2026-12-06 "Double perfect is the key.")
	"To find me, win a streak of Four, and then pass The Final Step.", // author 2026-12-13 (was "... a streak of Five.")
	"My name is N_N__-____00. I am unstoppable.",
	"You will never take my treasure from me.",
	"You will never find me by cheating.",
	"I do not present myself to Basic fighters.",
};
constexpr int kHintCount = int(sizeof kHints / sizeof kHints[0]);

} // namespace secretc
