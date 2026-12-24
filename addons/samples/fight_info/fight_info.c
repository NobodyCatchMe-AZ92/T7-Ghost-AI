/* T7 Single Player Expansion - sample plugin "Fight Info" (interface 1): a live readout of the fight in its F1 section.
 * Shows the three callbacks (draw, game_frame, tick) and get_fight.
 *
 * Build (Visual Studio's "x64 Native Tools Command Prompt", in the folder with this file and t7ghost_addon.h):
 *     cl /nologo /O2 /MT /LD fight_info.c /Fe:fight_info.dll
 * Install: a folder in  TEKKEN 7\TekkenGame\Binaries\Win64\t7ghost\!ADD-ONs\  with fight_info.dll and pack.txt.
 * It only shows things: pack.txt says  screen_only = yes  - so it is also drawn and called while online.
 */
#include <stdio.h>
#include <string.h>
#include "t7ghost_addon.h"

static const T7GhostHost *H;
static volatile long g_frames, g_ticks; /* how often game_frame / tick were called */
static volatile int g_lowest[2] = { 100, 100 }; /* each player's lowest health this round (kept by game_frame) */
static volatile int g_round;

/* the game's thread, once per fight frame: keep it short */
static void game_frame(void *user)
{
	T7GhostFight f;
	(void)user;
	++g_frames;
	memset(&f, 0, sizeof f);
	f.size = sizeof f;
	if (!H->get_fight(H, &f))
		return;
	if (f.round != g_round || !f.fighting)
	{
		if (f.round != g_round)
			g_lowest[0] = g_lowest[1] = 100;
		g_round = f.round;
	}
	if (f.p[0].health < g_lowest[0])
		g_lowest[0] = f.p[0].health;
	if (f.p[1].health < g_lowest[1])
		g_lowest[1] = f.p[1].health;
}

/* the mod's background thread, about 30 times a second */
static void tick(void *user)
{
	(void)user;
	++g_ticks;
}

static const char *battle_name(int t)
{
	return t == T7GHOST_BATTLE_ARCADE ? "Arcade" : t == T7GHOST_BATTLE_TREASURE ? "Treasure" : t == T7GHOST_BATTLE_VS ? "Versus"
		: t == T7GHOST_BATTLE_PRACTICE ? "Practice" : "?";
}

/* the F1 menu, while this plugin's part is open */
static void draw(void *user)
{
	T7GhostFight f;
	char line[200];
	int i;
	(void)user;
	memset(&f, 0, sizeof f);
	f.size = sizeof f;
	if (!H->get_fight(H, &f))
		H->ui_text(H, "No fight (menus or loading).");
	else
	{
		snprintf(line, sizeof line, "%s battle%s%s%s - stage %d %s - round %d (%s) - frame %u", battle_name(f.battle_type),
			f.game_mode == T7GHOST_MODE_ONLINE ? ", ONLINE" : "", f.game_mode == T7GHOST_MODE_PRACTICE ? ", practice mode" : "",
			f.game_mode == T7GHOST_MODE_REPLAY ? ", replay" : "", f.stage, f.stage_name, f.round, f.fighting ? "fighting" : "not fighting", f.frame);
		H->ui_text(H, line);
		snprintf(line, sizeof line, "Round timer: %.1f seconds left (%d frames)", f.time_left / 60.0, f.time_left);
		H->ui_text(H, line);
		for (i = 0; i < 2; ++i)
		{
			const T7GhostPlayer *p = &f.p[i];
			snprintf(line, sizeof line, "P%d %s (id %d, %s): health %d%% (lowest this round %d%%), rounds won %d, move %d, position x %.0f  height %.0f  z %.0f",
				i + 1, p->name[0] ? p->name : "?", p->character, p->is_cpu ? "CPU" : "player", p->health, g_lowest[i], p->rounds_won, p->move_id,
				p->x, p->y, p->z);
			H->ui_text(H, line);
		}
		snprintf(line, sizeof line, "Distance: %.0f", f.p[0].distance);
		H->ui_text(H, line);
	}
	snprintf(line, sizeof line, "Called so far: %ld game frame(s), %ld tick(s).", (long)g_frames, (long)g_ticks);
	H->ui_text(H, line);
}

int t7ghost_addon_init(const T7GhostHost *host, T7GhostAddon *addon)
{
	/* get_fight is the last field of the host this plugin uses: an older mod would not have it */
	if (host->api < 1 || host->size < sizeof(T7GhostHost))
		return 0;
	H = host;
	addon->api = T7GHOST_ADDON_API;
	addon->draw = draw;
	addon->game_frame = game_frame;
	addon->tick = tick;
	host->log(host, "fight info ready");
	return 1;
}
