// v2.0 W7 Mokujin M3 (2026-12-22): his NAME (Models\Mokujin\Mokujin START HERE.md section 10; the author approved the plan 2026-12-22).
// The author: "MOKUJIN" in Simple Select, after Lidia, in the player's list only - never in the CPU's list there, never a Ghost Battle
// opponent; his name pictures on Character Select and the lifebars (skins.hpp shows them, asking skapi::g_moku_*). Jin's voice and
// portraits stay as placeholders.
// Simple Select (the research notes 15.18): its list builder 0x47A9E0(obj, ..) asks 0x3200D0(select manager, std::vector<int> *out) for the
// characters = every cell of Character Select's grid (his planted cell = a SECOND 6), sorted by each character's order byte (record
// +0x2B), then makes one map entry per position (obj +0x678; node +0x20 position, +0x28 char). Here:
//  - 0x3200D0's other six callers lose that second 6 (no list of the game shows Jin twice);
//  - Simple Select's list gets it right after Lidia (56; at the end without her): the LAST 6 of the map = his entry (its node);
//  - its text key: 0x31E480(mgr, char) called at 0x47C07D / 0x47C3B0 (the node in the caller's [rsp+0x30] / [rsp+0x50]) answers
//    "t7g_mokujin", which the text lookup (csf::g_text_extra) answers with his name in the case of Jin's own;
//  - the CPU panel never shows his position (gbmenu.hpp g_ss_hidden_pos: its left / right steer the game's own step past it, wrapping
//    only on a press as the game does - build 1 skipped him in the refresh and holding right ran round and round, build 2 shortened the
//    list for the CPU's input, which did not cover Ghost Battle's Ghost-only row);
//  - the confirm 0x477090(obj) (called once, before +0x5D8 = 1; the cancel goes to 0x47B070) sets the player's side to Mokujin or not
//    (sel::g_pick: Practice's fight reload and Ghost Battle's next fight follow it); a Mokujin player's cursor starts on his entry.
namespace moku::names {
constexpr uintptr_t kList = 0x3200D0, kBuild = 0x47A9E0, kKey = 0x31E480, kConfirm = 0x477090, kTextTbl = 0x34CE9E0, kMapFind = 0x476580;
constexpr uintptr_t kRetSimple = 0x47AA7D, kRetKey[2] = { 0x47C082, 0x47C3B5 }; // return addresses (build 1 had the calls' own: no MOKUJIN text)
constexpr int kKeySlot[2] = { 0x30, 0x50 };
constexpr int32_t kLidia = 56;
constexpr uintptr_t kP1 = 0x688, kCpu = 0xA00; // the panels
const char kKeyName[] = "t7g_mokujin";
uintptr_t g_obj = 0, g_node = 0; // the Simple Select object whose list holds him, his entry's map node (game thread)
int g_pos = -1;                   // his list position there
bool g_listed = false;            // the last Simple Select list got him (list hook -> builder hook)
int g_start_frames = 0;           // the player panel's refreshes since the list was made (his entry as the start, below)
bool g_started = false;
int g_frames2 = 0; // the second panel's refreshes since the list was made (two players)
bool g_started2 = false;

bool planted_now() // his cell holds Jin's 6 in the grid now
{
	uintptr_t p40 = 0, p58 = 0;
	int a = -1;
	return sel::row_arrays(p40, p58) && t7::rd(p40 + 4 * sel::kCol, a) && a == sel::kBase;
}

// ---- the list ----
using ListFn = uintptr_t(__fastcall *)(uintptr_t, uintptr_t);
ListFn g_list_orig = nullptr;
uintptr_t __fastcall list_hook(uintptr_t mgr, uintptr_t out)
{
	const bool simple = uintptr_t(_ReturnAddress()) - t7::exe_base() == kRetSimple;
	const bool want = simple && !sel::online_now() && sel::unlocked();
	// Simple Select's list holds him whenever he is unlocked offline, also when his cell is not in the grid now (Ghost Battle's Simple
	// Select had none, author's test 2026-12-22): then the cell is put in for this one call
	uintptr_t p40 = 0, p58 = 0;
	int cell = -1;
	const bool temp = want && sel::row_arrays(p40, p58) && t7::rd(p40 + 4 * sel::kCol, cell) && cell == sel::kEmpty;
	if (temp)
		*reinterpret_cast<volatile int *>(p40 + 4 * sel::kCol) = sel::kBase, *reinterpret_cast<volatile int *>(p58 + 4 * sel::kCol) = sel::kBase;
	const uintptr_t r = g_list_orig(mgr, out);
	if (temp)
		*reinterpret_cast<volatile int *>(p40 + 4 * sel::kCol) = sel::kEmpty, *reinterpret_cast<volatile int *>(p58 + 4 * sel::kCol) = sel::kEmpty;
	if (simple)
		g_listed = false;
	uint64_t b = 0, e = 0;
	if (!out || !t7::rd(out, b) || !t7::rd(out + 8, e) || !b || e <= b || (e - b) % 4 || (e - b) / 4 > 512 || !(temp || planted_now()))
	{
		if (want)
			logf("moku names: Simple Select's list - no entry for Mokujin (his grid cell %s, char %d)", p40 ? "read" : "not found", cell);
		return r;
	}
	int32_t *const v = reinterpret_cast<int32_t *>(uintptr_t(b));
	size_t n = size_t(e - b) / 4;
	int32_t *const first = std::find(v, v + n, sel::kBase);
	int32_t *const second = first == v + n ? v + n : std::find(first + 1, v + n, sel::kBase);
	if (second == v + n)
	{
		if (want)
			MK_DLOG("moku names: Simple Select's list - no second Jin from his cell (cell char %d%s)", cell, temp ? ", put in for the call" : "");
		return r;
	}
	std::move(second + 1, v + n, second); // the planted cell's 6 out
	--n;
	if (simple && !sel::online_now() && sel::unlocked())
	{
		int32_t *at = std::find(v, v + n, kLidia);
		const bool lidia = at != v + n;
		if (lidia)
			++at;
		std::move_backward(at, v + n, v + n + 1); // the room the removed one left
		*at = sel::kBase;
		++n;
		g_listed = true;
		MK_DLOG("moku names: Simple Select's list - Mokujin %s (entry %zu of %zu%s)", lidia ? "after Lidia" : "at the end (no Lidia)", size_t(at - v) + 1, n,
			temp ? "; his cell put in for the call" : "");
	}
	*reinterpret_cast<volatile uint64_t *>(out + 8) = b + n * 4;
	return r;
}
uintptr_t node_at(uintptr_t obj, int pos, int &ch)
{
	uintptr_t it[2] = {}, head = 0;
	int32_t key = pos;
	ch = -1;
	gb::fn<void(__fastcall *)(uintptr_t, uintptr_t *, int32_t *)>(kMapFind)(obj + 0x678, it, &key);
	t7::rd(obj + 0x678, head);
	return it[0] && it[0] != head && t7::rd(it[0] + 0x28, ch) ? it[0] : 0;
}

// ---- his name as text: the lookup answers our key ----
const char *(*g_text_prev)(const char *) = nullptr;
const char *text_for(const char *key)
{
	if (key && strcmp(key, kKeyName) == 0)
	{
		static const char *name = nullptr;
		if (!name)
		{
			uint64_t tbl = 0;
			const char *jin = nullptr;
			if (csf::g_text_orig && t7::rd(t7::exe_base() + kTextTbl, tbl) && tbl)
				jin = reinterpret_cast<const char *>(csf::g_text_orig(uintptr_t(tbl), "char_06"));
			char got[64] = {};
			bool lower = false;
			if (jin && t7::safe_copy(got, uintptr_t(jin), sizeof got - 1))
				for (const char *c = got; *c; ++c)
					lower |= *c >= 'a' && *c <= 'z';
			name = lower ? "Mokujin" : "MOKUJIN";
			MK_DLOG("moku names: Jin's own text name \"%s\" - his \"%s\"", got, name);
		}
		return name;
	}
	return g_text_prev ? g_text_prev(key) : nullptr;
}
void chain_text() // once, at the first Simple Select (every start-up chain is in place by then; game thread)
{
	static bool done = false;
	if (std::exchange(done, true))
		return;
	g_text_prev = csf::g_text_extra.load();
	csf::g_text_extra = &text_for;
}

using BuildFn = void(__fastcall *)(uintptr_t, uintptr_t);
BuildFn g_build_orig = nullptr;
void __fastcall build_hook(uintptr_t obj, uintptr_t a2)
{
	chain_text();
	g_listed = false;
	g_build_orig(obj, a2);
	g_obj = obj, g_node = 0, g_pos = -1, g_start_frames = 0, g_started = false, g_frames2 = 0, g_started2 = false;
	uint64_t count = 0;
	if (!g_listed)
		return;
	if (!t7::rd(obj + 0x680, count) || count == 0 || count > 256)
		return logf("moku names: Simple Select %p - no list size - Mokujin's entry not marked", (void *)obj);
	for (int p = int(count) - 1; p >= 0 && !g_node; --p)
		if (int ch = -1; const uintptr_t node = node_at(obj, p, ch))
			if (ch == sel::kBase)
				g_node = node, g_pos = p;
	int before = -1;
	if (g_pos > 0)
		node_at(obj, g_pos - 1, before);
	MK_DLOG("moku names: Simple Select %p - MOKUJIN = list position %d of %llu (the one before: char %d)", (void *)obj, g_pos, count, before);
}

using KeyFn = uintptr_t(__fastcall *)(uintptr_t, int);
KeyFn g_key_orig = nullptr;
uintptr_t __fastcall key_hook(uintptr_t mgr, int ch)
{
	if (ch == sel::kBase && g_node)
	{
		const uintptr_t ra = uintptr_t(_ReturnAddress()) - t7::exe_base();
		const int i = ra == kRetKey[0] ? 0 : ra == kRetKey[1] ? 1 : -1;
		uintptr_t node = 0; // the caller's map iterator, on its stack: the caller's rsp = where our return address is + 8
		if (i >= 0 && t7::rd(uintptr_t(_AddressOfReturnAddress()) + 8 + kKeySlot[i], node) && node == g_node)
			return uintptr_t(kKeyName);
	}
	return g_key_orig(mgr, ch);
}

// ---- the CPU's row never shows him; a Mokujin player's cursor starts on his entry ----
// VS Battle (author 2026-12-23: P2 plays Mokujin too, but P2's list ended at Lidia and its cursor started on Jin): there the second panel
// is player 2's, not a CPU's - the game's own flag obj +0x641 (its input code reads panel 1 from player 2 when set, else from the menu
// player). With it, the second panel lists him, starts on him and its confirm decides P2's Mokujin as the first panel's does P1's
bool two_players(uintptr_t obj)
{
	uint8_t two = 0;
	return obj && t7::rd(obj + 0x641, two) && two != 0;
}
// (VS Ghost Opponent / Ghost VS Ghost, 2026-12-24: a VS Simple Select whose Ghost panels gbmenu's g_ss_hide_panels names hides him there)
int hidden_pos(uintptr_t obj) { return obj == g_obj && (!two_players(obj) || (gbm::g_ss_hide_panels && gbm::g_ss_hide_panels(obj) > 0)) ? g_pos : -1; }

// ---- his Customized Slots row (author 2026-12-23: Simple Select let MOKUJIN pick Jin's costumes - Custom 1 put Jin in Jin's custom costume
// in the fight). While a panel's Character field is on his entry: the row is skipped by up / down, its value is blank, and the panel's slot
// stays 0 (Jin's stock 1P underneath, as his Character Select cell decides - a preset still gives his set, a custom one went round it).
// Every Simple Select (VS, Practice, Ghost Battle, Arcade / Treasure). Facts: panel = obj +0x688 + panel * 0x378; up / down = the menu
// stepper 0x2C42D0 on the cursor +0x200 (rows +0x208), then 0x478F30(obj, panel) maps it to the row id +0x20C through the exe's tables
// (two players 0x28193B0 = 0 1 3 4; one player 0x28193C0 = 0 1 2 3 4, its CPU panel 0x28193D8): row id 1 = Customized Slots. The row
// highlight 0x47C430 follows +0x200 later in the frame. The value: 0x47C570(obj, panel) sets $OptionValue_L1 / _R1 from the panel's name
// list (+0x0, char * per slot) when the slot +0x23C differs from the shown +0x240. The refresh 0x47C010 redoes the costume list and slot
// only when the character id +0x25C differs from +0x260 - his entry and Jin's are both 6, so on moving onto / off his entry +0x260 = -1
// lets the game do its own character change (leaving him, the field comes back as the game's own choice). Confirm reads +0x23C (0x47A2C3).
constexpr uintptr_t kRowMap = 0x478F30, kSlotText = 0x47C570;
constexpr int kRowSlots = 1;
uintptr_t panel_at(uintptr_t obj, int panel) { return obj + kP1 + uintptr_t(panel) * 0x378; }
bool panel_on_moku(uintptr_t obj, int panel)
{
	int32_t pos = -1;
	return (panel == 0 || panel == 1) && obj && obj == g_obj && g_pos >= 0 && t7::rd(panel_at(obj, panel) + 0x220, pos) && pos == g_pos;
}
using RowMapFn = void(__fastcall *)(uintptr_t, int);
RowMapFn g_rowmap_orig = nullptr;
uintptr_t g_row_obj = 0;
int g_row_last[2] = { -1, -1 };
void __fastcall rowmap_hook(uintptr_t obj, int panel)
{
	g_rowmap_orig(obj, panel);
	if (panel != 0 && panel != 1)
		return;
	if (obj != g_row_obj)
		g_row_obj = obj, g_row_last[0] = g_row_last[1] = -1;
	const uintptr_t pp = panel_at(obj, panel);
	int32_t cur = -1, n = 0, row = -1;
	t7::rd(pp + 0x200, cur), t7::rd(pp + 0x208, n), t7::rd(pp + 0x20C, row);
	if (row == kRowSlots && n > 2 && cur >= 0 && cur < n && panel_on_moku(obj, panel))
	{
		const int last = g_row_last[panel];
		const int step = last >= 0 && last != cur && (last - cur + n) % n == 1 ? -1 : 1; // came from below = up, else down
		const int to = (cur + step + n) % n;
		*reinterpret_cast<volatile int32_t *>(pp + 0x200) = to;
		g_rowmap_orig(obj, panel);
		MK_DLOG("moku names: Simple Select panel %d - Customized Slots skipped (Mokujin): cursor %d -> %d (%s)", panel, cur, to, step > 0 ? "down" : "up");
		cur = to;
	}
	g_row_last[panel] = cur;
}
const char kBlank[] = "";
using SlotTextFn = void(__fastcall *)(uintptr_t, int);
SlotTextFn g_slottext_orig = nullptr;
void __fastcall slottext_hook(uintptr_t obj, int panel)
{
	if (!panel_on_moku(obj, panel))
		return g_slottext_orig(obj, panel);
	const uintptr_t pp = panel_at(obj, panel);
	*reinterpret_cast<volatile int32_t *>(pp + 0x23C) = 0; // Jin's stock 1P underneath (never one of Jin's presets / customs)
	uintptr_t *name = reinterpret_cast<uintptr_t *>(pp); // slot 0's name
	int32_t shown = -1;
	t7::rd(pp + 0x240, shown);
	const uintptr_t keep = std::exchange(*name, reinterpret_cast<uintptr_t>(kBlank));
	g_slottext_orig(obj, panel);
	*name = keep;
	if (shown != 0)
		MK_DLOG("moku names: Simple Select panel %d - Customized Slots blank (Mokujin; slot 0 = Jin's stock 1P underneath)", panel);
}
// before every panel refresh: his entry and Jin's share id 6 - moving onto / off his entry gets the game's own character change
void slot_char_change(uintptr_t obj, int panel)
{
	if ((panel != 0 && panel != 1) || obj != g_obj || g_pos < 0)
		return;
	const uintptr_t pp = panel_at(obj, panel);
	int32_t pos = -1, shown = -1;
	t7::rd(pp + 0x220, pos), t7::rd(pp + 0x224, shown);
	if (pos != shown && (pos == g_pos || shown == g_pos))
		*reinterpret_cast<volatile int32_t *>(pp + 0x260) = -1;
}

// ---- backing out of the character window keeps his entry (author's test 2026-12-24, VS Ghost Opponent's Simple Select: on his entry,
// A then B gave Jin). A on the Character row opens the panel's character window (+0x259 = 1, exe 0x47A8B6); the task's window loop
// 0x478AB0 steps +0x220 with up / down (0x478B2D / 0x478B7F ...) and draws with 0x47C1A0(obj, panel) every frame; its Cancel
// (0x2C3E90 at 0x478D1E) puts the position back on the FIRST entry whose character is the panel's +0x25C (loop 0x478D42..0x478E36,
// then +0x224 = -1 and the refresh 0x47C010) - Jin's own entry for him (both 6). Every panel and Simple Select (not only the modes'):
// a jump from his entry straight onto a Jin entry that is no step (+-1, or a wrap at the ends) is that restore -> his entry again.
// Tracked in the window's draw (its steps) and before every refresh.
constexpr uintptr_t kWinDraw = 0x47C1A0;
uintptr_t g_seen_obj = 0;
int g_seen_pos[2] = { -1, -1 };
void back_out_keep(uintptr_t obj, int panel)
{
	if ((panel != 0 && panel != 1) || !obj || obj != g_obj || g_pos < 0)
		return;
	if (obj != g_seen_obj)
		g_seen_obj = obj, g_seen_pos[0] = g_seen_pos[1] = -1;
	const uintptr_t pp = panel_at(obj, panel);
	int32_t pos = -1;
	uint64_t count = 0;
	if (!t7::rd(pp + 0x220, pos) || !t7::rd(obj + 0x680, count) || count < 2 || count >= 256 || pos < 0 || pos >= int(count))
		return;
	const int last = g_seen_pos[panel], n = int(count);
	const bool step = pos - last == 1 || last - pos == 1 || (pos == 0 && last == n - 1) || (pos == n - 1 && last == 0);
	int ch = -1;
	if (last == g_pos && pos != g_pos && !step && node_at(obj, pos, ch) && ch == sel::kBase)
	{
		*reinterpret_cast<volatile int32_t *>(pp + 0x220) = g_pos;
		*reinterpret_cast<volatile int32_t *>(pp + 0x224) = -1; // the refresh redoes the panel (as after the game's own restore)
		logf("moku names: Simple Select panel %d - backed out of the character window on MOKUJIN: the game put the cursor on Jin's entry %d, "
			"his entry %d again", panel, pos, g_pos);
		pos = g_pos;
	}
	g_seen_pos[panel] = pos;
}
using WinDrawFn = void(__fastcall *)(uintptr_t, int);
WinDrawFn g_windraw_orig = nullptr;
void __fastcall windraw_hook(uintptr_t obj, int panel)
{
	back_out_keep(obj, panel);
	g_windraw_orig(obj, panel);
}

void start_cursor(uintptr_t obj, int panel);
void refresh_cb(uintptr_t obj, int panel)
{
	back_out_keep(obj, panel);
	start_cursor(obj, panel);
	back_out_keep(obj, panel); // the start cursor may have put it on his entry (a step of its own, not the restore)
	slot_char_change(obj, panel); // after the start cursor (it may move the position onto his entry)
}
void start_cursor(uintptr_t obj, int panel)
{
	if (obj != g_obj || g_pos < 0 || (panel != 0 && (panel != 1 || !two_players(obj))))
		return;
	bool &started = panel == 0 ? g_started : g_started2;
	int &frames = panel == 0 ? g_start_frames : g_frames2;
	if (started || ++frames > 30)
		return;
	const uintptr_t pp = obj + (panel == 0 ? kP1 : kCpu);
	int32_t pos = -1, side = -1;
	t7::rd(pp + 0x220, pos), t7::rd(pp + 0x218, side);
	int ch = -1;
	if (pos < 0 || side < 0 || side > 1 || !node_at(obj, pos, ch) || ch != sel::kBase)
		return;
	started = true;
	if (pos != g_pos && sel::g_pick[side].load())
	{
		*reinterpret_cast<volatile int32_t *>(pp + 0x220) = g_pos;
		MK_DLOG("moku names: Simple Select - side %d plays Mokujin: the cursor starts on his entry (position %d, not Jin's %d; panel %d)", side, g_pos, pos, panel);
	}
}

// ---- the confirm: the player's pick decides ----
using ConfirmFn = void(__fastcall *)(uintptr_t);
ConfirmFn g_confirm_orig = nullptr;
void __fastcall confirm_hook(uintptr_t obj)
{
	int32_t pos = -1, side = -1, cpu_side = -1, ch = -1;
	t7::rd(obj + kP1 + 0x220, pos), t7::rd(obj + kP1 + 0x218, side), t7::rd(obj + kCpu + 0x218, cpu_side), t7::rd(obj + kP1 + 0x25C, ch);
	const bool his = obj == g_obj && g_pos >= 0 && pos == g_pos && ch == sel::kBase && !sel::online_now();
	if ((side == 0 || side == 1) && two_players(obj) && cpu_side == (side ^ 1)) // VS: the second panel is player 2's
	{
		int32_t pos2 = -1, ch2 = -1;
		t7::rd(obj + kCpu + 0x220, pos2), t7::rd(obj + kCpu + 0x25C, ch2);
		const bool his2 = obj == g_obj && g_pos >= 0 && pos2 == g_pos && ch2 == sel::kBase && !sel::online_now();
		MK_DLOG("moku names: Simple Select confirmed (two players) - side %d %s, side %d %s", side, his ? "plays MOKUJIN" : "does not play Mokujin", cpu_side,
			his2 ? "plays MOKUJIN" : "does not play Mokujin");
		sel::g_pick[side] = his, sel::g_pick[cpu_side] = his2;
	}
	else if (side == 0 || side == 1)
	{
		MK_DLOG("moku names: Simple Select confirmed - side %d %s (position %d, char %d; CPU side %d)%s", side, his ? "plays MOKUJIN" : "does not play Mokujin",
			pos, ch, cpu_side, sel::g_pick[side ^ 1].load() ? " - the other side no longer" : "");
		sel::g_pick[side] = his, sel::g_pick[side ^ 1] = false; // the CPU / dummy never plays him
	}
	else
		logf("moku names: Simple Select confirmed - the player's side reads %d: the picks stay as they were", side);
	for (int panel = 0; panel < 2; ++panel)
		if (panel_on_moku(obj, panel))
			*reinterpret_cast<volatile int32_t *>(panel_at(obj, panel) + 0x23C) = 0; // the confirm reads it: Jin's stock 1P underneath
	g_confirm_orig(obj);
}

// ---- for skins.hpp: his name pictures ----
bool side_is_moku(int side)
{
	if (side < 0 || side > 1 || secret::g_boss_fight || csf::online_now())
		return false;
	const uintptr_t cfg = gb::battle_cfg();
	int32_t ch = -1;
	return cfg && t7::rd(cfg + gb::kCfgChar + side * 4, ch) && ch == sel::kBase && sel::is_moku(side);
}
bool files_on() { return model::g_live >= 0 && csf::g_live[model::g_live].active.load(); }

void install()
{
	struct H { uintptr_t rva; std::vector<uint8_t> pro; void *hook; void **orig; const char *what; };
	const H hs[] = {
		{ kList, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x56 }, (void *)&list_hook, (void **)&g_list_orig, "character list" },
		{ kBuild, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55 }, (void *)&build_hook, (void **)&g_build_orig, "Simple Select list" },
		{ kKey, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xDA }, (void *)&key_hook, (void **)&g_key_orig, "character name key" },
		{ kConfirm, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89 }, (void *)&confirm_hook, (void **)&g_confirm_orig, "Simple Select confirm" },
		{ kRowMap, { 0x48, 0x63, 0xC2, 0x4C, 0x69, 0xC0, 0x78, 0x03, 0x00, 0x00 }, (void *)&rowmap_hook, (void **)&g_rowmap_orig, "Simple Select rows" },
		{ kSlotText, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x4C, 0x63, 0xCA, 0x49 }, (void *)&slottext_hook, (void **)&g_slottext_orig, "Simple Select costume value" },
		{ kWinDraw, { 0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x55, 0x48, 0x81, 0xEC, 0x00, 0x02 }, (void *)&windraw_hook, (void **)&g_windraw_orig, "Simple Select character window" },
	};
	for (const H &h : hs)
	{
		void *at = reinterpret_cast<void *>(t7::exe_base() + h.rva);
		if (coex::cmp(at, h.pro.data(), h.pro.size()) != 0 || MH_CreateHook(at, h.hook, h.orig) != MH_OK || MH_EnableHook(at) != MH_OK)
			logf("moku names: the %s hook is OFF (unexpected code)", h.what);
	}
	gbm::g_ss_hidden_pos = &hidden_pos, gbm::g_ss_refresh_cb = &refresh_cb;
	skapi::g_moku_side = &side_is_moku, skapi::g_moku_files = &files_on, skapi::g_moku_cell = &sel::on_cell;
	logf("moku names: ready (Simple Select after Lidia, not in the CPU's list; name pictures MOK)");
}
} // namespace moku::names
