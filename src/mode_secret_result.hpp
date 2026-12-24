// v2.0 W6 6a step 5 (2026-12-06): the secret boss fight's result screens (design doc "Losing to / Winning the ...
// fight"; the author's answers 2026-12-06: straight on to the next random Ghost - no post-match menu; the texts in the
// game's metal letters, all caps; the chest opens by itself; the fight's music keeps playing; 1 boss win = 1 chest, 15 at
// most, counted by secret_wins).
//
// When the boss fight's result window comes (gbmenu.hpp secret_items: one hidden "Continue" row), result_start() runs
// this sequence on the game thread (result_tick, from mode_secret.hpp frame):
//   black fades in -> every game movie hidden (as the Ghost Tournament's WINNER! screen: tourney::hide_one) -> the
//   artwork (t7ghost\machine\machined.png / machinec.png) with the message and the chest rows, drawn UNDER the game's UI
//   (overlay.hpp boss_result_draw, underlay.hpp) so the game's chest movie and reward notice play in front of it ->
//   on a win with a chest left: the game's chest opening (chests.hpp, 1 Rainbow) and her reward's window (unlocks.hpp,
//   W7 Step B4) -> the chest turns open; the 5th: "YOU THOUGHT ..." and a new row of 5 slides in under the others; the
//   last (chests_max() = 5 in 2.0; and any win after it): "MY TREASURE... IT'S ALL GONE..." -> (A) Continue ->
//   black -> the movies back, the window's "Continue" pressed (a random Ghost, a random stage) -> the black lifts when
//   the result window has closed.
// Chests on screen: 5 while fewer than 5 are open, 10 from 5, 15 from 10 (design doc), never more than chests_max() (2026-12-20: 5 in
// 2.0 = one row; an update that switches on more rewards shows its rows at once). The chest pictures are the game's
// own (SW_UI_Result_Lightning TresureBox_Rainbow_1 closed / _3 open), read from the player's paks by overlay.hpp.
#pragma once
namespace unlk { int machine_given(); int machine_live(); void machine_grant(int r, bool preview); bool machine_show(); } // unlocks.hpp (W7 B4)

namespace secret {

enum RState { kRNone, kRBlackIn, kRShow, kRChest, kRNotice, kRAfter, kRReady, kROut, kRLoad, kRLift };
enum Msg { kMsgLose, kMsgWin, kMsgMore, kMsgGone, kMsgCount };
int chests_max() { return unlk::machine_live(); } // her chests = her rewards switched on (unlocks.hpp kMachineLive: 5 in 2.0, rows of 5 up to 15)

// render thread reads (overlay.hpp)
std::atomic<int> g_r{ kRNone }, g_r_msg{ kMsgLose }, g_r_prev_msg{ -1 }, g_r_opened{ 0 }, g_r_rows{ 1 };
std::atomic<bool> g_r_won{ false }, g_r_chest{ false }; // won / a chest opens on this screen
std::atomic<ULONGLONG> g_r_t0{ 0 }, g_r_reveal{ 0 }, g_r_msg_t{ 0 }, g_r_rows_t{ 0 }, g_r_out{ 0 }, g_r_lift{ 0 };
std::atomic<ULONGLONG> g_r_text_t{ 0 }, g_r_chests_t{ 0 }; // the first message / the chest rows fade in from here
// timing (author 2026-12-06): the artwork alone 3 s (was 5 s); win: the message, 3 s, then the chests and the opening; loss: the
// message and the chests together. A message change: the old one fades out, 1 s with no text, the new one fades in;
// the next row of chests slides in 3 s after "YOU THOUGHT ..." is in.
constexpr ULONGLONG kArtAlone = 3000, kFade = 600, kTextHold = 3000, kMsgGap = 1000, kRowsWait = 3000, kSlide = 700;
constexpr ULONGLONG kMsgIn = kFade + kMsgGap; // a changed message starts fading in this long after the change
std::atomic<int> req_result{ 0 }; // dev (F1): 1 preview the loss, 2 preview the win (nothing saved, no next fight)
std::atomic<int> req_wins{ -1 };  // dev (F1): set secret_wins
bool g_r_preview = false;
// game thread
int g_r_wins = 0, g_r_step = 0;
ULONGLONG g_r_state_t = 0, g_r_hide_t = 0, g_r_closed = 0, g_r_at = 0;

int rows_for(int opened) { return std::min(opened / 5 + 1, chests_max() / 5); } // 5 a row; the last row stays (an update's new rows show at once - author 2026-12-20)

// the messages (hidden in the DLL like the boss screen's texts - one of them names the boss); 1-2 lines each
constexpr auto kMsgLose1 = hide("YOU WILL NEVER TAKE MY TREASURE,");
constexpr auto kMsgLose2 = hide("WEAKLING.");
constexpr auto kMsgWin1 = hide("YOU HAVE UNLOCKED");
constexpr auto kMsgWin2 = hide("NANCY'S TREASURE!");
constexpr auto kMsgMore1 = hide("YOU THOUGHT THAT WAS ALL THE TREASURE I HAD?");
constexpr auto kMsgMore2 = hide("PATHETIC.");
constexpr auto kMsgGone1 = hide("MY TREASURE... IT'S ALL GONE...");
std::vector<std::string> msg_lines(int m)
{
	switch (m)
	{
	case kMsgLose: return { reveal(kMsgLose1), reveal(kMsgLose2) };
	case kMsgWin: return { reveal(kMsgWin1), reveal(kMsgWin2) };
	case kMsgMore: return { reveal(kMsgMore1), reveal(kMsgMore2) };
	default: return { reveal(kMsgGone1) };
	}
}

bool result_active() { const int s = g_r; return s != kRNone && s < kRLoad; } // the window's input / rows stand aside
bool result_visible() { return g_r != kRNone; }

// the boss fight's result window opened (gbmenu.hpp secret_items; any thread)
void result_start(bool won, bool preview)
{
	if (preview && !savesafe::ready()) // 2026-12-14: a preview opens a chest + window (the game saves after it)
		return logf("secret: dev preview refused - the game has not read the save data yet (open it from the main menu)");
	int none = kRNone;
	if (!g_r.compare_exchange_strong(none, kRBlackIn))
		return;
	g_r_preview = preview;
	// W7 Step B4: the chests are her rewards given (machine_rewards); a win with one left opens the next (a dev
	// preview shows it without saving)
	const int given = unlk::machine_given();
	const bool chest = won && given < chests_max();
	const int wins = chest ? given + 1 : given;
	g_r_wins = wins, g_r_won = won, g_r_chest = chest;
	const int opened = chest ? wins - 1 : std::min(wins, chests_max());
	g_r_opened = opened, g_r_rows = rows_for(opened), g_r_rows_t = 0;
	g_r_msg = !won ? kMsgLose : chest ? kMsgWin : kMsgGone, g_r_prev_msg = -1, g_r_msg_t = 0;
	g_r_reveal = 0, g_r_out = 0, g_r_lift = 0, g_r_closed = 0, g_r_text_t = 0, g_r_chests_t = 0, g_r_step = 0;
	g_r_t0 = g_r_state_t = GetTickCount64();
	wsnd::g_quiet_dropped = 0, wsnd::g_quiet_since = GetTickCount64(), wsnd::g_quiet_battle = true; // the win pose's sounds end with the cut to black:
	const bool stopped = wsnd::stop_battle_sounds();          // nothing new (the flag), and what plays is stopped
	bsnd::cut(); // W6 Build 1: her own sounds too (the fight's music plays on - the author's wish)
	logf("secret: result screen%s (%s, machine wins %d, chests open %d of %d%s)", preview ? " preview (dev)" : "", won ? "won" : "lost", wins, opened, rows_for(opened) * 5,
		chest ? ", one opens now" : "");
	if (!stopped)
		logf("secret: result screen - the fighters' playing sounds could not be stopped");
}

// v2.0 W6 Build 2b (author 2026-12-07): the player's YOU WIN banner (YouWin_mc, in SW_UI_Result) shows with their win
// pose after her lose pose - from then the result movie stays up and only its summary part (_root.Result_mc: fight
// money, stats) is shrunk; its own scale comes back with the screen's end
} // namespace secret
namespace boss { bool banner_now(); } // secret_boss.hpp
namespace secret {
struct ResultMc { uintptr_t w = 0; double sx = 100, sy = 100; } g_result_mc;
void result_mc_hide(uintptr_t w)
{
	hud::DisplayInfo di;
	if (!hud::clip_info(w, "_root.Result_mc", di, 0))
		return;
	if (g_result_mc.w != w)
	{
		g_result_mc.w = w, g_result_mc.sx = hud::di_d(di, 0x18), g_result_mc.sy = hud::di_d(di, 0x20);
		logf("secret: the result movie stays up for YOU WIN - its summary part hidden (scale %.0f / %.0f)", g_result_mc.sx, g_result_mc.sy);
	}
	hud::di_d(di, 0x18) = 0, hud::di_d(di, 0x20) = 0;
	hud::clip_info(w, "_root.Result_mc", di, 0x18);
}
void result_mc_restore()
{
	if (!g_result_mc.w)
		return;
	bool live = false;
	tourney::for_each_loaded_movie([&](uintptr_t w, const std::wstring &) { live |= w == g_result_mc.w; });
	hud::DisplayInfo di;
	if (live && hud::clip_info(g_result_mc.w, "_root.Result_mc", di, 0))
		hud::di_d(di, 0x18) = g_result_mc.sx, hud::di_d(di, 0x20) = g_result_mc.sy, hud::clip_info(g_result_mc.w, "_root.Result_mc", di, 0x18);
	g_result_mc = ResultMc{};
}
// every game movie but the chest opening and the reward notice, hidden (again: a rebuilt movie shows up at its own scale)
void hide_movies()
{
	tourney::for_each_loaded_movie([](uintptr_t w, const std::wstring &n) {
		if (!n.empty() && n != L"SW_UI_Result_Lightning" && w != notices::movie())
			tourney::hide_one(w, n);
	});
}

void set_msg(int m, ULONGLONG now)
{
	g_r_prev_msg = g_r_msg.load(), g_r_msg = m, g_r_msg_t = now;
}

// game thread, every frame (mode_secret.hpp frame)
void result_tick()
{
	if (const int w = req_wins.exchange(-1); w >= 0)
		modes::set_int("secret_wins", w), logf("secret: dev - machine wins set to %d", w);
	if (const int r = req_result.exchange(0))
		result_start(r == 2, true);
	const int st = g_r;
	if (st == kRNone)
	{
		// author 2026-12-06: the game's fight money summary and match stats flashed up before the cut to black (they come
		// before the result window, which is our cue). Their movies (SW_UI_Result, SW_UI_Result_RankGauge - loaded with the
		// fight, used only now) are kept hidden through the boss fight's win pose (battle phase 8); the screen's end
		// (hide_menu(false)) or the next fight's load brings them back.
		if (g_boss_fight && t7::read_global(warmup::kPhase) == 8)
			tourney::for_each_loaded_movie([](uintptr_t w, const std::wstring &n) {
				if (n == L"SW_UI_Result" && boss::banner_now())
					tourney::show_one(w), result_mc_hide(w);
				else if (n == L"SW_UI_Result" || n == L"SW_UI_Result_RankGauge")
					tourney::hide_one(w, n);
			});
		return;
	}
	const bool a = st >= kRShow && st <= kRReady && tourney::pressed()[0]; // read every tick of the screen: an A held from the
	                                                                         // fight or the chest notice does not count later
	const ULONGLONG now = GetTickCount64();
	const bool chest = g_r_chest;
	if (st >= kRShow && st <= kRReady && st != kRNotice && now - g_r_hide_t >= 500)
		g_r_hide_t = now, hide_movies();
	switch (st)
	{
	case kRBlackIn:
		if (now - g_r_t0 >= 450) // fully black: hide the game's screens, then the artwork comes up
		{
			hide_movies();
			g_r_hide_t = g_r_reveal = g_r_state_t = now;
			g_r_text_t = now + 500 + kArtAlone; // after the black has lifted off the artwork (0.5 s)
			g_r_chests_t = g_r_won ? g_r_text_t + kFade + kTextHold : g_r_text_t.load();
			g_r = kRShow;
		}
		break;
	case kRShow:
		if (chest && now >= g_r_chests_t + kFade + 400) // the chests are in: the next one opens
		{
			if (chests::start(1, chests::kRainbow))
			{
				g_r = kRChest;
				unlk::machine_grant(g_r_wins, g_r_preview); // W7 Step B4: recorded now (quitting during the chest keeps it)
			}
			else
				g_r_opened = g_r_wins, g_r = kRAfter, g_r_state_t = now;
		}
		else if (!chest && now >= std::max(g_r_text_t.load(), g_r_chests_t.load()) + kFade)
			g_r = kRReady, g_r_state_t = now;
		break;
	case kRChest:
		if (!chests::busy() || chests::tick())
		{
			g_r_opened = g_r_wins;
			logf("secret: chest %d opened", g_r_wins);
			if (unlk::machine_show()) // W7 Step B4: the reward's window (the game's own unlock window)
				g_r = kRNotice;
			else
				g_r = kRAfter, g_r_state_t = now;
		}
		break;
	case kRNotice:
		if (!notices::busy())
			g_r = kRAfter, g_r_state_t = now;
		break;
	case kRAfter: // step 0: 0.6 s after the notice; 1: waiting for the next row; 2: waiting to offer Continue
		if (g_r_step == 0 && now - g_r_state_t >= 600)
		{
			if (g_r_wins % 5 == 0 && g_r_wins < chests_max()) // a milestone: the taunt, then (3 s after it is in) the next row of 5
				set_msg(kMsgMore, now), g_r_at = now + kMsgIn + kFade + kRowsWait, g_r_step = 1;
			else if (g_r_wins == chests_max())
				set_msg(kMsgGone, now), g_r_at = now + kMsgIn + kFade, g_r_step = 2;
			else
				g_r = kRReady, g_r_state_t = now;
		}
		else if (g_r_step == 1 && now >= g_r_at)
		{
			g_r_rows = rows_for(g_r_wins), g_r_rows_t = now;
			logf("secret: %d chests - the next row of 5 slides in", g_r_wins);
			g_r_at = now + kSlide, g_r_step = 2;
		}
		else if (g_r_step == 2 && now >= g_r_at)
			g_r = kRReady, g_r_state_t = now;
		break;
	case kRReady:
		if (a && now - g_r_state_t >= 800)
			g_r_out = now, g_r = kROut;
		break;
	case kROut:
		if (now - g_r_out >= 550) // fully black: the game's screens back, then on to the next random Ghost
		{
			tourney::hide_menu(false);
			result_mc_restore();
			if (g_r_preview)
				;
			else if (gbm::g_state == gbm::kOpen && !gbm::g_items.empty() && g_brain)
				gbm::g_sel = 0, gbm::confirm(g_brain); // the window's only row: Continue
			else
				logf("secret: result screen - the end-of-match window was not open (state %d)", gbm::g_state.load());
			logf("secret: result screen closed - on to the next Ghost");
			g_r = kRLoad, g_r_state_t = now, g_r_closed = 0;
		}
		break;
	case kRLoad: // the black stays until the result window has gone (the next fight is loading)
		if (t7::read_global(kResultMenu) == 0)
		{
			if (!g_r_closed)
				g_r_closed = now;
			else if (now - g_r_closed >= 400)
				g_r_lift = now, g_r = kRLift;
		}
		else
			g_r_closed = 0;
		if (now - g_r_state_t > 10000)
			g_r_lift = now, g_r = kRLift;
		break;
	case kRLift:
		if (now - g_r_lift >= 500)
		{
			g_r = kRNone, wsnd::g_quiet_battle = false;
			logf("secret: result screen over (%u fighter sound(s) not played under it)", wsnd::g_quiet_dropped.load());
		}
		break;
	}
}

// any scene request (the player left): everything off
void result_reset()
{
	wsnd::g_quiet_battle = false;
	if (g_r.exchange(kRNone) != kRNone)
	{
		tourney::hide_menu(false);
		result_mc_restore();
		logf("secret: result screen ended by a scene change");
	}
}

} // namespace secret
