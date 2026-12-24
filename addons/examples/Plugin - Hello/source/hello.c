/* T7 Single Player Expansion - the smallest plugin (ADDONS.md, "The smallest plugin").
 * Build in Visual Studio's x64 Native Tools Command Prompt, in this folder (t7ghost_addon.h is next to it):
 *     cl /nologo /O2 /MT /LD hello.c /Fe:hello.dll
 */
#include "t7ghost_addon.h"

static const T7GhostHost *H;
static int g_count;

static void draw(void *user)
{
	(void)user;
	H->ui_text(H, "Hello from a plugin.");
	if (H->ui_button(H, "Count"))
		H->set_int(H, "count", ++g_count); /* kept for the next game start */
}

int t7ghost_addon_init(const T7GhostHost *host, T7GhostAddon *addon)
{
	H = host;
	g_count = host->get_int(host, "count", 0);
	addon->api = T7GHOST_ADDON_API;
	addon->draw = draw;
	host->log(host, "hello");
	return 1;
}
