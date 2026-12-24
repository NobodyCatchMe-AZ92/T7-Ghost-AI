/* T7 Single Player Expansion - crash test plugins (interface 1), for testing the crash-on-load guard. NOT for players.
 *
 *     cl /nologo /O2 /MT /LD crash_test.c /I..\.. /Fe:crash_fault.dll
 *     cl /nologo /O2 /MT /LD /DCRASH_EXIT crash_test.c /I..\.. /Fe:crash_exit.dll
 *
 * crash_fault.dll : its start function writes to address 0 -> T7 Single Player Expansion catches the fault, switches the add-on off
 *                   and the game goes on.
 * crash_exit.dll  : its start function ends the game's process on the spot (as a hard crash would) -> at the NEXT
 *                   game start T7 Single Player Expansion finds its "was being loaded" marker and switches the add-on off.
 * crash_later.dll : (/DCRASH_LATER) starts fine, then a thread of its own writes to address 0 after 40 seconds - the
 *                   case T7 Single Player Expansion cannot catch. At the NEXT game start F1 shows the orange "the game did not
 *                   close normally last time" note on it (and on every other plugin that was running).
 */
#include <windows.h>
#include "t7ghost_addon.h"

#ifdef CRASH_LATER
static DWORD WINAPI later(LPVOID arg)
{
	volatile int *nowhere = 0;
	(void)arg;
	Sleep(40000);
	*nowhere = 1;
	return 0;
}
#endif

int t7ghost_addon_init(const T7GhostHost *host, T7GhostAddon *addon)
{
	(void)addon;
#ifdef CRASH_LATER
	addon->api = T7GHOST_ADDON_API;
	host->log(host, "crash test: started; a thread of mine brings the game down in 40 seconds");
	CloseHandle(CreateThread(NULL, 0, later, NULL, 0, NULL));
	return 1;
#elif defined(CRASH_EXIT)
	host->log(host, "crash test: ending the game now (the marker must switch me off at the next start)");
	TerminateProcess(GetCurrentProcess(), 3);
#else
	{
		volatile int *nowhere = 0;
		host->log(host, "crash test: writing to address 0 now (the fault must be caught)");
		*nowhere = 1;
	}
#endif
	return 1;
}
