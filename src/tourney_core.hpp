// v2.0 W2 step 1 (2026-11-22): Ghost Tournament core - the bracket model, no game code (unit-tested in
// tests/tourney_test.cpp). Shaped after the game's own Online Tournament bracket screen (spawned offline in spike S2,
// the project log 2026-11-22), so every match side is one screen slot:
//  - single elimination, 15 slots: 0-7 Round 1, 8-11 Semi Finals, 12-13 Final, 14 Victory (the champion)
//  - double elimination, 28 slots: 0-7 Round 1, 8-11 Loser's Round 1, 12-15 Round 2, 16-19 Loser's Round 2,
//    20-21 Semi Finals (winners' final), 22-23 Loser's Round 3, 24-25 Loser's Final, 26-27 Grand Final.
//    The screen has no bracket-reset match, so the Grand Final is one match (like the game's online tournaments).
// 4-8 entrants (the player + 3-7 Ghosts). Seeding is shuffled (the game's "tournament_shuffle"); the 8 places of
// Round 1 follow the usual seed order 1-8 4-5 2-7 3-6, so the missing seeds (byes) meet the top seeds and never
// each other while 5+ entrants play. A side with nobody in it (a bye) loses without a fight.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace tcore {

constexpr int kNobody = -1;  // an empty side: a bye, or the loser of a bye match (nobody drops)
constexpr int kPending = -2; // filled when an earlier match ends

enum Type { kSingle = 1, kDouble = 0 }; // the game's bracket screen config value (S2: 1 = single, 0 = double)

struct Side
{
	int entrant = kPending;
	int rounds = 0; // round wins in this match (the screen's $AcqRoundNum)
	int slot = -1;  // screen slot
};
struct Match
{
	Side s[2];
	const char *round = "";
	int win_to = -1, win_side = 0;   // where the winner goes (-1 = the end)
	int lose_to = -1, lose_side = 0; // where the loser goes (-1 = out)
	int winner = kPending;           // entrant, kNobody (both sides empty) or kPending
	bool bye = false;                // decided without a fight
	int out_place = 0;               // the loser's final placement when it is out here
	int tier = 0;                    // round order (author 2026-11-23: Ghost matches never run ahead of the player's round)
	bool done() const { return winner != kPending; }
	bool ready() const { return !done() && s[0].entrant != kPending && s[1].entrant != kPending; }
};

struct Bracket
{
	Type type = kSingle;
	int n = 0;                     // entrants
	std::vector<Match> m;
	std::vector<int> place;        // per entrant: final placement (1 = champion, 0 = still in)
	int champion = kPending;
	int champion_slot = -1;        // single: slot 14 shows the champion

	// ---- building
	static constexpr int kSeedOrder[8] = { 0, 7, 3, 4, 1, 6, 2, 5 }; // place in Round 1 -> seed (0-based)
	void make(Type t, const std::vector<int> &seeded) // seeded[k] = entrant with seed k+1 (size 4-8)
	{
		type = t, n = int(seeded.size());
		place.assign(n, 0), champion = kPending, champion_slot = -1;
		m.clear();
		auto add = [&](const char *round, int sa, int sb, int out_place, int tier) {
			Match x;
			x.round = round, x.s[0].slot = sa, x.s[1].slot = sb, x.out_place = out_place, x.tier = tier;
			m.push_back(x);
			return int(m.size()) - 1;
		};
		auto link_w = [&](int from, int to, int side) { m[from].win_to = to, m[from].win_side = side; };
		auto link_l = [&](int from, int to, int side) { m[from].lose_to = to, m[from].lose_side = side; };
		if (t == kSingle)
		{
			for (int i = 0; i < 4; ++i)
				add("Round 1", i * 2, i * 2 + 1, 5, 0);
			add("Semi Finals", 8, 9, 3, 1), add("Semi Finals", 10, 11, 3, 1);
			add("Final", 12, 13, 2, 2);
			link_w(0, 4, 0), link_w(1, 4, 1), link_w(2, 5, 0), link_w(3, 5, 1), link_w(4, 6, 0), link_w(5, 6, 1);
			champion_slot = 14;
		}
		else
		{
			for (int i = 0; i < 4; ++i)
				add("Round 1", i * 2, i * 2 + 1, 0, 0);                        // 0-3 (losers drop)
			add("Loser's Round 1", 8, 9, 7, 1), add("Loser's Round 1", 10, 11, 7, 1); // 4-5
			add("Round 2", 12, 13, 0, 1), add("Round 2", 14, 15, 0, 1);                // 6-7
			add("Loser's Round 2", 16, 17, 5, 2), add("Loser's Round 2", 18, 19, 5, 2); // 8-9
			add("Semi Finals", 20, 21, 0, 2);                                        // 10 (winners' final)
			add("Loser's Round 3", 22, 23, 4, 3);                                    // 11
			add("Loser's Final", 24, 25, 3, 4);                                      // 12
			add("Grand Final", 26, 27, 2, 5);                                        // 13
			for (int i = 0; i < 4; ++i)
				link_w(i, 6 + i / 2, i % 2), link_l(i, 4 + i / 2, i % 2);
			link_w(4, 8, 0), link_w(5, 9, 0);
			// the Round 2 losers drop crosswise (no immediate rematch with the player they lost to in Round 1 / LR1)
			link_w(6, 10, 0), link_l(6, 9, 1), link_w(7, 10, 1), link_l(7, 8, 1);
			link_w(8, 11, 0), link_w(9, 11, 1);
			link_w(10, 13, 0), link_l(10, 12, 0);
			link_w(11, 12, 1);
			link_w(12, 13, 1);
		}
		for (int p = 0; p < 8; ++p)
		{
			const int seed = kSeedOrder[p];
			m[p / 2].s[p % 2].entrant = seed < n ? seeded[seed] : kNobody;
		}
		settle();
	}
	// shuffled seeding of entrants 0..count-1 (the player is entrant 0 by convention)
	void make_shuffled(Type t, int count, std::mt19937 &rng)
	{
		std::vector<int> s(count);
		for (int i = 0; i < count; ++i)
			s[i] = i;
		std::shuffle(s.begin(), s.end(), rng);
		make(t, s);
	}

	// ---- playing
	// the matches that can be fought now, in screen order
	std::vector<int> playable() const
	{
		std::vector<int> r;
		for (int i = 0; i < int(m.size()); ++i)
			if (m[i].ready())
				r.push_back(i);
		return r;
	}
	// a fought match ends: side 0 or 1 won, with the round wins of each side
	bool report(int mi, int winner_side, int rounds0, int rounds1)
	{
		if (mi < 0 || mi >= int(m.size()) || !m[mi].ready() || (winner_side != 0 && winner_side != 1))
			return false;
		Match &x = m[mi];
		x.s[0].rounds = rounds0, x.s[1].rounds = rounds1;
		decide(mi, winner_side);
		settle();
		return true;
	}
	bool over() const { return champion != kPending; }
	// the match the given entrant fights next (-1 = none ready / out)
	int next_match_of(int e) const
	{
		for (int i = 0; i < int(m.size()); ++i)
			if (m[i].ready() && (m[i].s[0].entrant == e || m[i].s[1].entrant == e))
				return i;
		return -1;
	}
	bool alive(int e) const { return e >= 0 && e < n && place[e] == 0; }
	// the round tier the entrant is at: its earliest unfinished match (a big number once it is out / the champion)
	int tier_of(int e) const
	{
		int t = 1000;
		for (const Match &x : m)
			if (!x.done() && (x.s[0].entrant == e || x.s[1].entrant == e))
				t = std::min(t, x.tier);
		return t; // (a player waiting for an opponent is already placed in that next match)
	}

private:
	void put(int to, int side, int e)
	{
		if (to >= 0)
			m[to].s[side].entrant = e;
	}
	void decide(int mi, int ws)
	{
		Match &x = m[mi];
		const int w = x.s[ws].entrant, l = x.s[1 - ws].entrant;
		x.winner = w;
		put(x.win_to, x.win_side, w);
		if (x.lose_to >= 0)
			put(x.lose_to, x.lose_side, l);
		else if (l >= 0)
			place[l] = x.out_place;
		if (x.win_to < 0)
		{
			champion = w;
			if (w >= 0)
				place[w] = 1;
		}
	}
	// decide every match with an empty side (byes) - repeatedly, as byes travel on
	void settle()
	{
		for (bool again = true; again;)
		{
			again = false;
			for (int i = 0; i < int(m.size()); ++i)
			{
				Match &x = m[i];
				if (!x.ready() || (x.s[0].entrant != kNobody && x.s[1].entrant != kNobody))
					continue;
				x.bye = true;
				decide(i, x.s[0].entrant == kNobody ? 1 : 0); // both empty: nobody goes on
				again = true;
			}
		}
	}
};

} // namespace tcore
