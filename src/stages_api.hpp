// v2.0 W4 step 4.7 (2026-12-05): what the fight code (Ghost Battle's rotation, Team Battle, Simple Select) needs from the
// Custom Stage Framework, declared ahead of it - stages_cs.hpp comes later in main.cpp and defines these. Game thread.
#pragma once
#include <string>
#include <vector>

namespace csf
{
// a Custom Slot a fight can be set up on now (offline, its record or its 4th-row place is there)
struct FightSlot
{
	int id = -1;      // the Custom Slot's own stage id (12-22, 25-27): what our own lists and picks use
	int base = -1;    // the stage it is made for
	int slot = 0;     // 1..14
	std::string name; // UTF-8, as on the F1 menu
	std::wstring wname;
	bool row4 = false; // no record of its own: its fight is set up as `base` and routed (see stages_cs.hpp, "routes")
};
// in Custom Slot order; empty online or while the framework is off
const std::vector<FightSlot> &fight_slots();
// A fight is about to be set up on stage `id` by OUR code (a game stage id or a Custom Slot id): returns the id to hand
// the game (the slot's base stage for a 4th-row slot - the route is set), or -1 when `id` is a Custom Slot that is not
// available now. Always call it, also for a game stage: it drops the route of the fight before.
int fight_stage(int id, const char *who);
// what a fight set up as the game stage `id` is now: `id`, or the Custom Slot id a route turns it into
int fight_code(int id);
// how many random stages the game has picked so far (the hook on its random stage function)
unsigned random_picks();
// a fight starts (the battle flow 0x3F4870, every mode; team_vs.hpp's hook): what is loaded now = the stage set up last
void fight_flow(uintptr_t flow);
// Treasure Battle's next fight got its own stage (a special fight's) without a random pick: no route for it
void treasure_fixed_stage(bool fixed);
} // namespace csf
