// v2.0 Survival: the reward popups hidden (author 2026-11-22). Survival gives no rewards (norewards.hpp), so the result
// screen's money breakdown, rank points and money-bag notice are hidden. Seen in the menu trace of a Ghost Battle win
// (menutrace_20261019_025134): _root.Result_mc.FightMoney_mc (the breakdown + "Total"), _root.RankGauge_mc (the rank
// gauge; its bar is moved without Invoke, so the whole clip is hidden) and the dialog _root.WindowArea_L_mc titled
// "Fight Money Obtained" (waits for Ok).
// First try (blocking their Invoke calls) left the Total line and the gauge bar, and the money-bag notice invisible but
// still waiting for Ok (author's test). Now: the clips are made invisible through their display info (Scaleform
// DisplayInfo: +0x30 visible, flag 0x40 - same call as hud.hpp's position / scale), and the notice is confirmed for the
// player (menu input hook in gbmenu.hpp, Confirm 0x1000 from 300 ms after it opens until it closes, at most 3 s).
// Included after hud.hpp (clip_info). Game thread (inside the game's Invoke).
#pragma once

namespace tresult { std::string text_of(const char *key); } // tourney_screen.hpp (included later)
namespace norew {

bool set_visible(uintptr_t w, const char *path, bool on)
{
	hud::DisplayInfo di;
	if (!hud::clip_info(w, path, di, 0))
		return false;
	di.b[0x30] = on ? 1 : 0;
	return hud::clip_info(w, path, di, 0x40);
}

bool g_bag = false; // the left dialog is the money-bag notice
int g_hidden = 0;    // bits: FightMoney_mc 1, RankGauge_mc 2, WindowArea_L_mc 4 - hidden by us
bool (*g_moku_gauge)() = nullptr; // v2.0 W7 (2026-12-22): the player played Mokujin (rankless) - his rank gauge hidden too (moku_rank.hpp)
bool invoke_filter(uintptr_t w, uintptr_t method, uintptr_t args, uintptr_t argc)
{
	if (!method || t7::read_global(t7::kBattleType) != t7::kBattleTreasure)
		return false;
	const char *m = reinterpret_cast<const char *>(method);
	auto starts = [m](const char *p) { return std::strncmp(m, p, std::strlen(p)) == 0; };
	// the notices: hidden in Survival, and in Ghost Battle with "Skip unlock popups" (v2.0, author 2026-11-22: the rewards are
	// still given there - only the windows go)
	const ghost::Brain *b = g_brain;
	const bool notices = !g_own_reward && (active() || (b && b->cfg.ghost_battle && b->cfg.gb_skip_unlock_popups));
	const bool gauge_off = active() || (g_moku_gauge && g_moku_gauge()); // the rank gauge: also after a Mokujin match (he is rankless)
	{ // the money breakdown / rank gauge: shown outside Survival (again, if a Survival run / Mokujin's match hid them in the same movie)
		static const char *const kClips[] = { "_root.Result_mc.FightMoney_mc", "_root.RankGauge_mc" };
		for (int i = 0; i < 2; ++i)
			if (!(i ? gauge_off : active()) && (g_hidden >> i) & 1 && starts(kClips[i]))
			{
				const bool ok = set_visible(w, kClips[i], true); // test 2 (2026-12-22): Jin's gauge stayed hidden after Mokujin's match -
				if (ok)                                          // the bit is cleared only once it is really shown again
					g_hidden &= ~(1 << i);
				if (i)
					logf("moku rank: the result screen's rank gauge shown again%s", ok ? "" : " - FAILED (tried again at its next call)");
			}
	}
	if (gauge_off && starts("_root.RankGauge_mc."))
	{
		if (!(g_hidden & 2) && !active())
			logf("moku rank: the result screen's rank gauge hidden (Mokujin or Unranked battles)");
		set_visible(w, "_root.RankGauge_mc", false), g_hidden |= 2;
		return false;
	}
	if (!notices && (g_hidden & 4) && starts("_root.WindowArea_L_mc"))
		set_visible(w, "_root.WindowArea_L_mc", true), g_hidden &= ~4, g_bag = false;
	if (!notices)
		return false;
	if (active() && starts("_root.Result_mc.FightMoney_mc."))
	{
		set_visible(w, "_root.Result_mc.FightMoney_mc", false), g_hidden |= 1;
		return false;
	}
	if (starts("_root.WindowArea_L_mc.Window_mc.WindowContents_mc.DT_Title_mc.SetHtmlText") && argc >= 1)
	{
		int32_t type = 0;
		uint64_t data = 0;
		t7::rd(args + 0x18, type), t7::rd(args + 0x20, data);
		char t[128] = {};
		if (type == 6 && data)
			t7::safe_copy(t, uintptr_t(data), sizeof t - 1);
		// money bag / chest item. v2.0d (2026-12-27): also in the game's LANGUAGE - the game's own text for the same keys
		// (unlock_msg_020 / unlock_msg_003 in system.bin), as tourney_pause.hpp does; the English alone missed every
		// other language (the window was neither hidden nor confirmed)
		auto is = [&](const char *key, const char *english) {
			if (std::strncmp(t, english, std::strlen(english)) == 0)
				return true;
			const std::string g = tresult::text_of(key);
			return g.size() >= 4 && std::strncmp(t, g.c_str(), g.size()) == 0;
		};
		static bool s_logged = false;
		if (!s_logged && t[0])
			s_logged = true, logf("norew: reward window titles in the game's language: \"%s\" / \"%s\"", tresult::text_of("unlock_msg_020").c_str(),
				tresult::text_of("unlock_msg_003").c_str());
		const bool bag = t[0] && (is("unlock_msg_020", "Fight Money Obtained") || is("unlock_msg_003", "Unlocked Customization Item"));
		if (bag != g_bag)
			set_visible(w, "_root.WindowArea_L_mc", !bag), g_hidden = bag ? g_hidden | 4 : g_hidden & ~4;
		g_bag = bag;
		return false;
	}
	if (g_bag && starts("_root.WindowArea_L_mc.gotoAndPlay") && argc >= 1)
	{
		int32_t type = 0;
		uint64_t data = 0;
		t7::rd(args + 0x18, type), t7::rd(args + 0x20, data);
		char t[8] = {};
		if (type == 6 && data)
			t7::safe_copy(t, uintptr_t(data), sizeof t - 1);
		if (!std::strcmp(t, "Start"))
		{
			set_visible(w, "_root.WindowArea_L_mc", false), g_hidden |= 4;
			g_bag_confirm_at = GetTickCount64() + 300;
			logf("%s: reward notice hidden, confirmed for the player", active() ? "survival" : "gb");
		}
		else if (!std::strcmp(t, "End"))
			g_bag_confirm_at = 0;
	}
	return false;
}

} // namespace norew
