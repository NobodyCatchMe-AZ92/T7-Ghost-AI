// v2.0 W6 6a step 2 (2026-12-06): the secret boss trigger in Ghost Battle - the bookkeeping around secret_core.hpp.
// Included by main.cpp after ghostbattle.hpp, before gbmenu.hpp. Everything here is offline Ghost Battle only (the
// fight set-up below is reached from Treasure's next-fight code, which never runs online).
//  - a plain Ghost Battle fight is SET UP (gb::apply -> on_fight_set): the match is open; rules sampled
//  - every frame on the game thread (gbm::native_tick -> frame): round wins of the battle block (0x34CD4E0 +0x20 /
//    +0x110) are watched; a round is a Perfect when its winner is at full health (g_fight_permille, the last value
//    while the fight was on). The game's own "Perfect" announcer calls are counted next to it as a cross-check (log)
//  - the result window comes up ([exe+0x34D6C04] rises): the match is closed, the streak is updated (progress.txt:
//    secret_streak / secret_matches / secret_wins), a hint may be put on screen (overlay.hpp draws it)
//  - a scene request for the main menu (1) = Ghost Battle is left: the streak goes back to 0; so does a match that is
//    left unfinished (pause menu -> Character Select 4 / Main Menu 1). Character Select from the result window keeps it.
//  - closing the game = leaving: the first frame after a start clears a streak left in the file.
// Step 3 (2026-12-06): the trigger opens the challenge question in the end-of-match window (gbmenu.hpp open(): Yes /
// No, cursor on Yes - author); Yes = the boss fight next (stand-in Jack-7 on Mishima Building, first to 2, 600 % health
// for the CPU side only - gb::Choice::boss); No = the usual menu. After the boss fight the window offers only Continue /
// Return to Main Menu (never a rematch - author). The boss fight never counts toward the streak; a win adds secret_wins.
// The question and the after-boss window come up even with F1's end-of-match menu switched off (author).
// The boss's name is never written to the log or to progress.txt (author 2026-12-06).
#pragma once
#include "secret_core.hpp"
namespace bsnd { void cut(); } // secret_sound.hpp (included later)

namespace secret {

constexpr uintptr_t kResultMenu = 0x34D6C04; // non-zero exactly while Treasure's result menu is up (gbmenu.hpp)
constexpr int kSceneMainMenu = 1, kSceneCharSelect = 4;

// what the overlay draws (render thread reads)
std::atomic<int> g_hint{ -1 };            // index into secretc::kHints; -1 = nothing
std::atomic<ULONGLONG> g_hint_t{ 0 };     // when it was set (fade in)
std::atomic<ULONGLONG> g_hint_until{ 0 }; // dev "show a hint now": shown until then, result window or not
// the result window's flag was last seen up then (game thread). The hint shows while the flag is up or was up in the
// last 400 ms: the author's test 2026-12-06 saw no trigger note - the first version cleared the hint as soon as the
// flag read 0 once, and the flag seems to drop for a moment while the window is (re)built with our rows
std::atomic<ULONGLONG> g_menu_seen{ 0 };
// dev requests from the F1 panel (render thread -> game thread): 1 = streak to 4, 2 = a hint now, 3 = counters to 0
std::atomic<int> g_req{ 0 };
std::atomic<bool> g_force{ false }; // dev: the next plain Ghost Battle win triggers
std::atomic<bool> req_screen{ false }; // dev: preview the boss loading screen

// game thread (settle() may also run on the render thread - the overlay menu opens there - under g_mx)
std::mutex g_mx;
std::atomic<bool> g_in_match{ false };
bool g_allowed = true, g_menu_prev = false, g_started = false;
// step 3: the question is up (until answered), the boss fight is on, its result window is up
std::atomic<bool> g_challenge{ false }, g_boss_fight{ false }, g_after_boss{ false };
std::atomic<bool> g_boss_won{ false }; // the boss fight's result (step 5's screen)
void stage_tick();   // secret_stage.hpp (6c: the boss fight's stage look; included after the Custom Stage Framework)
std::atomic<bool> g_stage_want{ false }; // 6c: from the challenge's Yes until the boss fight is over
void result_tick();  // mode_secret_result.hpp (included after the tournament code it uses)
void result_reset();
void result_start(bool won, bool preview = false);
bool result_visible();
std::atomic<int> g_cpu_side{ 1 };
constexpr int kBossHealthPct = 400; // author 2026-12-07: 400 % (was 500, before that 600; design doc: 1050 instead of 175); breaks stay at 85 / 65 / 45 % of her bar

// step 4: the boss loading screen (drawn by overlay.hpp boss_screen_draw; author 2026-12-06: a mod-drawn screen in the
// layout of Arcade's boss screens). Author's timing (2026-12-06, round 3): from Yes a dip to black (0.5 s), black 1 s
// SILENT, the screen fades in from black (0.5 s) and holds 9 s (author: was 5 s), dips to black (0.5 s), the black holds SILENTLY 3 s,
// then fades into the match (0.6 s). The load takes ~7 s from Yes, so the game's switch to the intro (battle phase 1,
// exe+0x6E4490(1), ghostbattle.hpp phase_hook) is dropped until 10.3 s after Yes (drop_intro) and then made by frame().
// The game asks for it ONCE (from phase 39 - author's test 2026-12-06: the first version waited for phase 8, never
// made it and the black never lifted). The black lifts once 10.5 s are over AND the intro runs. A dev preview runs the
// same timeline without a game.
std::atomic<ULONGLONG> g_screen_t0{ 0 }, g_screen_out{ 0 };
std::atomic<bool> g_screen_preview{ false };
// kWait (author 2026-12-06): 1 s between the Yes press and the first dip - the menu's confirm sound plays out first
constexpr ULONGLONG kWait = 1000, kPreDip = 500, kPreBlack = kWait + 1500, kScreenIn = kWait + 2000, kScreenHold = kWait + 11000, kScreenDip = 500,
	kScreenBlack = kWait + 14500,
	kScreenOut = 600, kScreenMax = 25000;
// the thunder (author 2026-12-06: the game's boss-screen thunder, SE_Makuai_* - all the same sound; it strikes as the
// screen is about to finish fading in). t7ghost\machine\machinethunder.wav: SE_Makuai_HEI's media (AkBankBattle.bnk,
// Wwise IMA ADPCM, decoded with vgmstream), whole (8.5 s) at 30 % of the game's level (author) - it ends before the dip to black.
// Played by the mod (wsnd::play_machine) - the game's own sound is muted during the sequence.
constexpr ULONGLONG kThunderAt = kWait + 1900;
std::atomic<bool> g_thunder_done{ false };
std::atomic<bool> g_intro_dropped{ false };
bool holding_intro()
{
	const ULONGLONG t0 = g_screen_t0;
	return g_boss_fight && t0 && !g_screen_preview && !g_screen_out && GetTickCount64() - t0 < kScreenBlack - 200;
}
// phase_hook (game thread): true = drop this switch to the intro (phase 1) or straight to the round call (phase 3, the
// game skipped the intro from phase 0 - Build 3b); frame() makes the intro (phase 1) later either way
bool drop_intro(int phase)
{
	if (!holding_intro())
		return false;
	const int from = t7::read_global(warmup::kPhase);
	if (phase == 3 && (from == 1 || from == 3 || from == 4 || from == 5)) // not a start: the fight already runs (never seen)
		return false;
	if (!g_intro_dropped.exchange(true))
		logf("secret: the intro waits for the machine screen (%llu ms after Yes, phase %d asked %d)", GetTickCount64() - g_screen_t0, from, phase);
	return true;
}
// the game's sound is off (author 2026-12-06): from the first black until the black lifts into the match - the whole
// boss screen included. ALL of it (the Jukebox's master volume): music, and Mishima Building's ambience, which was heard
// under the screen with the music-only mute (author's test). The screen's own sounds (thunder, later) must therefore be
// played by the mod itself, not through the game's Wwise.
bool silent()
{
	const ULONGLONG t0 = g_screen_t0;
	if (!t0 || g_screen_out)
		return false;
	return GetTickCount64() - t0 >= kWait + kPreDip;
}
void screen_start(bool preview)
{
	g_screen_preview = preview, g_screen_out = 0, g_intro_dropped = false, g_thunder_done = false, g_screen_t0 = GetTickCount64();
	logf("secret: machine screen %s", preview ? "preview (dev)" : "shown");
}
// now (render thread): under = black over the game, a = the screen over that, over = black over the screen; false = off
bool screen_alpha(float &under, float &a, float &over)
{
	const ULONGLONG t0 = g_screen_t0, out = g_screen_out, now = GetTickCount64();
	if (!t0)
		return false;
	const float t = float(now - t0);
	auto ramp = [](float x) { return std::clamp(x, 0.0f, 1.0f); };
	under = ramp((t - kWait) / kPreDip);
	a = ramp((t - (kScreenIn - 500)) / 500.0f);
	over = ramp((t - kScreenHold) / kScreenDip);
	if (over >= 1)
		a = 0;
	if (out)
	{
		if (now - out >= kScreenOut)
			return false;
		under = a = 0, over = 1.0f - float(now - out) / kScreenOut;
	}
	return true;
}
// its two texts, kept out of the DLL as plain text (the boss's name stays a secret - author's rule)
template <size_t N> struct Hidden { char c[N]; };
template <size_t N> constexpr Hidden<N> hide(const char (&s)[N]) { Hidden<N> h{}; for (size_t i = 0; i < N; ++i) h.c[i] = char(s[i] ^ (0x5A + i * 7)); return h; }
template <size_t N> std::string reveal(const Hidden<N> &h) { std::string s; for (size_t i = 0; i + 1 < N; ++i) s += char(h.c[i] ^ (0x5A + i * 7)); return s; }
constexpr auto kScreenName = hide("NANCY-MI2000");
constexpr auto kScreenStage = hide("ROBOTIC RETRIBUTION");
std::string screen_name() { return reveal(kScreenName); }
std::string screen_stage() { return reveal(kScreenStage); }
std::string g_why;
int g_rounds = 2, g_prev[2] = { 0, 0 }, g_my_perfects = 0, g_all_perfects = 0;
uint32_t g_calls0 = 0;

secretc::State load() { return { modes::get_int("secret_streak"), modes::get_int("secret_matches"), modes::get_int("secret_wins") }; }
void save(const secretc::State &was, const secretc::State &now)
{
	if (now.streak != was.streak)
		modes::set_int("secret_streak", now.streak);
	if (now.matches != was.matches)
		modes::set_int("secret_matches", now.matches);
	if (now.wins != was.wins)
		modes::set_int("secret_wins", now.wins);
}

secretc::Ai medium()
{
	const ghost::AiValues &v = ghost::kAiPresets[2]; // Medium Challenge
	return { true, v.reaction, v.read, v.guard, v.decision, v.adapt, v.throw_break, v.punish, v.combo, v.walls, v.timers };
}
// the settings rules, sampled several times a match: one failed sample and the match does not count
void sample()
{
	ghost::Brain *b = g_brain;
	if (!g_allowed || !b)
		return;
	const ghost::Settings &c = b->cfg;
	secretc::Rules r;
	r.health_pct = c.mod_health, r.rounds_to_win = g_rounds;
	r.ai = { c.enabled && c.treasure, c.reaction_frames, c.input_read_chance, c.guard_skill, c.decision_skill, c.adapt, c.throw_break,
		c.punish_skill, c.combo_style, c.wall_awareness, c.timer_awareness };
	const std::string why = secretc::disallowed(r, medium());
	if (!why.empty())
		g_allowed = false, g_why = why;
}

void reset_streak(const char *why)
{
	const secretc::State s = load();
	if (s.streak)
	{
		secretc::State n = s;
		n.streak = 0;
		save(s, n);
		logf("secret: streak %d -> 0 (%s)", s.streak, why);
	}
}

void show_hint(int idx, ULONGLONG until = 0)
{
	g_hint_t = GetTickCount64(), g_hint_until = until, g_hint = idx;
}
void clear_hint(const char *why)
{
	if (g_hint.exchange(-1) >= 0)
		logf("secret: hint cleared (%s)", why);
}

int player_side();
// a plain Ghost Battle fight is set up (game thread, gb::apply); boss = the challenge's fight (gb::Choice::boss)
void on_fight_set(int rounds, bool boss)
{
	if (g_in_match && !g_boss_fight)
		reset_streak("the match before was not finished");
	g_challenge = false, g_after_boss = false, g_boss_fight = boss, g_cpu_side = player_side() ^ 1;
	wsnd::g_revenge = boss;
	g_stage_want = boss;
	if (boss)
		logf("secret: the machine fight is set up (P%d, first to %d, %d%% health)", g_cpu_side.load() + 1, rounds, kBossHealthPct);
	g_in_match = true, g_rounds = rounds, g_allowed = true, g_why.clear();
	g_my_perfects = g_all_perfects = 0;
	g_prev[0] = t7::read_global(warmup::kWins1), g_prev[1] = t7::read_global(warmup::kWins2);
	g_calls0 = wsnd::g_perfect_calls;
	if (GetTickCount64() >= g_hint_until)
		clear_hint("the next fight");
	sample();
}

// any scene request (game thread, gbm::scene_hook; the code the game is really given)
void on_scene(int code)
{
	if (GetTickCount64() >= g_hint_until)
		clear_hint("a scene change");
	if (code == kSceneMainMenu || (code == kSceneCharSelect && g_in_match))
	{
		if (g_boss_fight && g_in_match)
			logf("secret: the machine fight was left unfinished");
		reset_streak(code == kSceneCharSelect ? "the match was left for Character Select" : g_in_match ? "the match was left for the Main Menu" : "Ghost Battle was left");
		g_in_match = false, g_challenge = false, g_boss_fight = false, g_after_boss = false;
		wsnd::g_revenge = false, g_stage_want = false;
		result_reset();
		if (g_screen_t0 && !g_screen_out)
			g_screen_out = GetTickCount64();
	}
}

int player_side()
{
	int32_t side = 0;
	if (const uintptr_t me = gb::player_info(1))
		t7::rd(me + gb::kInfoSide, side);
	return side ? 1 : 0;
}

// 6c: the round-end hook (ghostbattle.hpp next_round_hook) asks this - true for every round end of the boss fight
bool hold_stage() { return g_boss_fight; }

void on_result()
{
	const int side = player_side();
	const int w[2] = { t7::read_global(warmup::kWins1), t7::read_global(warmup::kWins2) };
	if (g_boss_fight.exchange(false)) // the challenge's fight: never counted for the streak; a win = secret_wins + 1
	{
		wsnd::g_revenge = false, g_stage_want = false;
		const bool won = w[side] > w[side ^ 1];
		if (won)
			modes::set_int("secret_wins", modes::get_int("secret_wins") + 1);
		g_boss_won = won, g_after_boss = true;
		logf("secret: the machine fight %s %d-%d (machine wins by the player: %d)", won ? "won" : "lost", w[side], w[side ^ 1], modes::get_int("secret_wins"));
		return;
	}
	sample();
	secretc::Match m;
	m.mine = w[side], m.theirs = w[side ^ 1], m.my_perfects = g_my_perfects, m.allowed = g_allowed;
	m.force = g_force.exchange(false);
	const secretc::State was = load();
	secretc::State s = was;
	const secretc::Result r = secretc::on_match(s, m, int(gb::g_rng() % 100));
	save(was, s);
	const uint32_t calls = wsnd::g_perfect_calls - g_calls0;
	static const char *const kWhat[] = { "not won", "won, not counted", "won, counted", "the fifth win missed the mark", "the challenge is triggered" };
	logf("secret: match %d: %d-%d, your perfect rounds %d (all perfect rounds: ours %d, the game's calls %u) - %s%s%s - streak %d -> %d",
		s.matches, m.mine, m.theirs, m.my_perfects, g_all_perfects, calls, kWhat[r.what], r.what == secretc::kNotCounted ? ": " : "",
		r.what == secretc::kNotCounted ? g_why.c_str() : "", was.streak, s.streak);
	if (r.what == secretc::kTriggered)
		g_challenge = true; // the end-of-match window asks the question (gbmenu.hpp open)
	else if (r.hint)
	{
		const int idx = int(gb::g_rng() % secretc::kHintCount);
		logf("secret: hint %d shown", idx + 1);
		show_hint(idx);
	}
}

// the match's result, once: from the end-of-match window's open (gbmenu.hpp - it opens BEFORE frame() sees the result
// flag rise, and its rows depend on the outcome) or from frame() when no window of ours opens
void settle()
{
	std::lock_guard lk(g_mx);
	if (!g_in_match.exchange(false))
		return;
	on_result();
}

// what the end-of-match window shows (gbmenu.hpp open)
enum Window { kNormal, kQuestion, kAfterBoss };
int window() { return g_challenge ? kQuestion : g_after_boss ? kAfterBoss : kNormal; }
void answer(bool yes)
{
	if (!g_challenge.exchange(false))
		return;
	logf("secret: challenge %s", yes ? "accepted" : "declined");
	if (yes)
		g_stage_want = true, screen_start(false);
}

// main.cpp mods_tick (game thread): the health percent for this battle side - the boss side gets kBossHealthPct
int health_pct(int idx, int pct) { return g_boss_fight && idx == g_cpu_side ? kBossHealthPct : pct; }
// S8.9 (author 2026-12-12: "Force camera distance 200% while fighting" her): the Camera Distance setting reads as 200 in
// her fight (the top of its slider; the linked height follows as it does for the slider). Her scene cameras go their own way.
int camera_pct(int pct) { return g_boss_fight ? 200 : pct; } // S8.9: Camera Distance 200 % in her fight (author-tested)

// game thread, once a frame
void frame()
{
	if (!g_started) // a new game start = Ghost Battle was left
	{
		g_started = true;
		reset_streak("the game was closed");
	}
	if (const int req = g_req.exchange(0))
	{
		const secretc::State was = load();
		secretc::State s = was;
		if (req == 1)
			s.streak = secretc::kNeed - 1;
		else if (req == 3)
			s = {};
		save(was, s);
		if (req == 2)
			show_hint(int(gb::g_rng() % secretc::kHintCount), GetTickCount64() + 8000);
		logf("secret: dev request %d - streak %d, matches %d, wins %d", req, s.streak, s.matches, s.wins);
	}
	if (req_screen.exchange(false))
		screen_start(true);
	stage_tick();  // v2.0 W6 6c: the boss fight's stage look
	result_tick(); // v2.0 W6 step 5: the boss fight's result screen
	if (const ULONGLONG t0 = g_screen_t0; t0) // the boss screen: fade out once the fight's intro starts
	{
		const ULONGLONG now = GetTickCount64(), out = g_screen_out;
		if (!out && !g_thunder_done && now - t0 >= kThunderAt)
			g_thunder_done = true, logf("secret: machine screen thunder %s", wsnd::play_machine(L"machinethunder.wav") ? "played" : "NOT played (no file?)");
		if (!out)
		{
			int ph = t7::read_global(warmup::kPhase);
			if (g_intro_dropped && !holding_intro()) // the black has held its 3 s: the intro now
			{
				g_intro_dropped = false;
				if (ph != 1 && ph != 3 && ph != 4 && gb::g_phase_orig)
					gb::g_phase_orig(1), logf("secret: the intro starts (%llu ms after Yes; phase %d -> %d)", now - t0, ph, t7::read_global(warmup::kPhase)),
					ph = t7::read_global(warmup::kPhase);
			}
			const bool intro = g_boss_fight && now - t0 > 1500 && (ph == 1 || ph == 3 || ph == 4);
			if (g_screen_preview ? now - t0 >= kScreenBlack : (intro && now - t0 >= kScreenBlack) || now - t0 >= kScreenMax)
				g_screen_out = now, logf("secret: machine screen: the black lifts (%s, %llu ms after Yes)", g_screen_preview ? "preview" : intro ? "the intro runs" : "time limit", now - t0);
		}
		else if (now - out > kScreenOut)
			g_screen_t0 = 0;
	}
	const bool menu = t7::read_global(kResultMenu) != 0;
	if (g_in_match)
	{
		const int w[2] = { t7::read_global(warmup::kWins1), t7::read_global(warmup::kWins2) };
		if (w[0] != g_prev[0] || w[1] != g_prev[1])
		{
			const int side = player_side();
			for (int i = 0; i < 2; ++i)
				if (w[i] == g_prev[i] + 1) // this side won a round (both on a double KO)
				{
					const bool perfect = g_fight_permille[i] >= 1000;
					g_all_perfects += perfect;
					if (i == side)
						g_my_perfects += perfect;
				}
			g_prev[0] = w[0], g_prev[1] = w[1];
			sample();
		}
		if (menu && !g_menu_prev && t7::read_global(t7::kBattleType) == t7::kBattleTreasure)
			settle();
	}
	if (menu)
		g_menu_seen = GetTickCount64();
	g_menu_prev = menu;
}

// render thread (overlay.hpp): the text to draw at the bottom of the screen, alpha 0..1; false = nothing
bool hint_text(std::string &text, float &alpha)
{
	const int h = g_hint;
	if (h < 0)
		return false;
	const ULONGLONG now = GetTickCount64();
	if (now - g_menu_seen.load() > 400 && now >= g_hint_until)
		return false;
	if (h < secretc::kHintCount)
		text = secretc::kHints[h];
	else
		return false;
	alpha = std::clamp(float(now - g_hint_t) / 600.0f, 0.0f, 1.0f);
	return true;
}

} // namespace secret
