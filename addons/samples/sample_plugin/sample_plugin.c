/* T7 Single Player Expansion - sample plugin (interface 1): one of every F1 widget, settings that are kept, a log line.
 *
 * Build (x64 Native Tools Command Prompt for VS):
 *     cl /nologo /O2 /MT /LD sample_plugin.c /I..\.. /Fe:sample_plugin.dll
 * Install: a folder in  TEKKEN 7\TekkenGame\Binaries\Win64\t7ghost\!ADD-ONs\  with sample_plugin.dll and pack.txt.
 * It only shows things, so its pack.txt says  screen_only = yes  (its F1 section then also shows while online).
 */
#include <stdio.h>
#include "t7ghost_addon.h"

static const T7GhostHost *H; /* the mod; valid until the game closes */
static int g_check, g_number, g_choice, g_presses;
static float g_amount;
static const char *const kColours[] = { "Red", "Green", "Blue" };

static void draw(void *user)
{
	char line[128];
	(void)user;
	H->ui_text(H, "Hello from the sample plugin. These values are kept in t7ghost\\addons_settings.ini.");
	if (H->ui_checkbox(H, "A checkbox", &g_check))
		H->set_int(H, "check", g_check);
	if (H->ui_slider_int(H, "A whole number", &g_number, 0, 100))
		H->set_int(H, "number", g_number);
	if (H->ui_slider_float(H, "An amount", &g_amount, 0.0f, 1.0f))
		H->set_float(H, "amount", g_amount);
	if (H->ui_combo(H, "A choice", &g_choice, kColours, 3))
		H->set_int(H, "choice", g_choice);
	if (H->ui_button(H, "Write a line to t7ghost.log"))
	{
		++g_presses;
		H->set_int(H, "presses", g_presses);
		snprintf(line, sizeof line, "the button was pressed (%d time(s) so far); checkbox %d, number %d, amount %.2f, choice %s", g_presses,
			g_check, g_number, g_amount, kColours[g_choice]);
		H->log(H, line);
	}
	snprintf(line, sizeof line, "Button presses so far: %d", g_presses);
	H->ui_text(H, line);
}

int t7ghost_addon_init(const T7GhostHost *host, T7GhostAddon *addon)
{
	if (host->api < 1)
		return 0; /* a mod older than this plugin: do not use me */
	H = host;
	g_check = host->get_int(host, "check", 0) != 0;
	g_number = host->get_int(host, "number", 50);
	g_amount = host->get_float(host, "amount", 0.5f);
	g_choice = host->get_int(host, "choice", 0);
	if (g_choice < 0 || g_choice > 2)
		g_choice = 0;
	g_presses = host->get_int(host, "presses", 0);
	addon->api = T7GHOST_ADDON_API;
	addon->draw = draw;
	host->log(host, "sample plugin ready");
	return 1;
}
