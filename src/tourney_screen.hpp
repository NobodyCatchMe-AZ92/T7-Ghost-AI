// v2.0 W2 step 4 (prepared 2026-11-22, not wired yet): the game's own Online Tournament bracket screen, driven offline
// (route B). From spike S2 (recon code removed 2026-11-24; git history + the project log 2026-11-22), all on the game thread:
//  - create: 0x424690(task list, &cfg) allocates the 0x980-byte screen (ctor 0x4E5F20, which loads
//    SW_UI_OnlineTournament_Single / _Double) and registers it; task list = the session-long CCharacterSelect
//    [exe+0x34D5B90] (vtable exe+0x27DE610) + 0x50; cfg = {int type (1 single, 0 double), 0, 0, byte 0}
//  - its coroutine (0x4E7C50) loads the movie, then waits for byte +0x21 = 1 to play "Start" (show)
//  - slot texts: 0x4E9210(screen, slot, utf8, false) = $PlayerName<slot+1>, 0x4E9070(screen, slot, utf8, false) =
//    $AcqRoundNum<slot+1> (round wins). The PL label 0x4E8EE0 is NOT used: it crashed on slots past the screen's own
//    count (S2) and only shows the online avatar frame.
//  - remove: 0x556440(task list, screen). The blue background movie stays after removal (S2) - to be handled with the
//    red background work.
// Other lobby screens found (static, 2026-11-22) for later steps - same factory pattern (alloc, ctor, register
// {exec, obj} in the task list): chat window 0x3EA780(task list) (0x2D0 bytes, ctor 0x4874E0, SW_UI_ChatWindow; AS
// functions _root.AddComment via the result-Invoke 0x450DE0 from 0x487AA0 - 6 strings (icon "Off", name colour "Blue" / "Green",
// username, text colour "White", language "us", message; input limit 60 chars - author's trace 2026-11-22), _root.ClearAllComments, scroll), player
// list loader 0x4E0D80 (SW_UI_Online_PlayerList, coroutine 0x4DFCE0), Obi banner 0x4EBAD0, Result 0x4ED1F0 (factory
// 0x424AA0), Congratulations 0x4E97E0 (factory 0x4248B0), Exchange 0x4EB050.
#pragma once

namespace tscreen {

constexpr uintptr_t kOwner = 0x34D5B90, kOwnerVt = 0x27DE610, kCreate = 0x424690, kRemove = 0x556440,
	kSetName = 0x4E9210, kSetRounds = 0x4E9070;

uintptr_t g_screen = 0, g_owner = 0;
unsigned g_screen_no = 0; // +1 per bracket screen made (a new screen can reuse the old one's address)
int g_type = -1;

uintptr_t owner()
{
	uint64_t own = 0, vt = 0;
	const uintptr_t base = t7::exe_base();
	if (!t7::rd(base + kOwner, own) || !own || !t7::rd(uintptr_t(own), vt) || vt != base + kOwnerVt)
		return 0;
	return uintptr_t(own);
}

// game thread
bool create(tcore::Type type)
{
	if (g_screen)
		return true;
	g_owner = owner();
	if (!g_owner)
		return logf("tourney screen: no CCharacterSelect owner"), false;
	alignas(16) struct { int32_t type, a, b; uint8_t flag, pad[3]; } cfg = { int32_t(type), 0, 0, 0, {} };
	g_screen = gb::fn<uintptr_t(__fastcall *)(uintptr_t, void *)>(kCreate)(g_owner + 0x50, &cfg);
	++g_screen_no;
	g_type = int(type);
	logf("tourney screen: %s bracket %p", type == tcore::kSingle ? "single" : "double", (void *)g_screen);
	return g_screen != 0;
}
bool loaded()
{
	uint8_t l = 0;
	return g_screen && t7::rd(g_screen + 0x20, l) && l;
}
void show()
{
	if (g_screen)
		*reinterpret_cast<volatile uint8_t *>(g_screen + 0x21) = 1;
}
// Closing the way the game does (author's test 2026-11-23: removing it at once left its movie loaded - it came back in
// Options > Game Options). Its coroutine 0x4E7C50 checks, every frame: +0x23 = hide (back to waiting for +0x21),
// +0x24 = finish (plays its end, sets +0x22 = done, returns); the game's other screens are removed only once their done
// flag is set (e.g. 0x420FB9 waits on +0x9A1 before 0x556440). So: request_close(), then remove() once closed().
void request_close()
{
	if (g_screen)
		*reinterpret_cast<volatile uint8_t *>(g_screen + 0x24) = 1;
}
bool closed()
{
	uint8_t d = 0;
	return !g_screen || (t7::rd(g_screen + 0x22, d) && d);
}
void remove()
{
	if (!g_screen)
		return;
	if (owner() == g_owner)
		gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(kRemove)(g_owner + 0x50, g_screen);
	logf("tourney screen: removed %p", (void *)g_screen);
	g_screen = 0, g_type = -1;
}
int slot_count() { return g_type == tcore::kSingle ? 15 : g_type == tcore::kDouble ? 28 : 0; }
void set_name(int slot, const std::string &utf8)
{
	if (g_screen && slot >= 0 && slot < slot_count())
		gb::fn<void(__fastcall *)(uintptr_t, int, const char *, bool)>(kSetName)(g_screen, slot, utf8.c_str(), false);
}
void set_rounds(int slot, const std::string &text) // "" = blank
{
	if (g_screen && slot >= 0 && slot < slot_count())
		gb::fn<void(__fastcall *)(uintptr_t, int, const char *, bool)>(kSetRounds)(g_screen, slot, text.c_str(), false);
}

// write the whole bracket: every side's entrant name and, for fought matches, the round wins; the champion slot
// (single elimination) once decided. names[entrant] = username. Byes stay blank.
// a match's node on the tree (the online lobby's own highlight, 2026-11-24): 0x4E91E0(screen, node, state) plays the
// label [screen+0x398 + state*8] - 0 "Normal", 1 "Select" (lit), 2 "Select_to_Normal" - on [screen+0x328 + node*8];
// node = the match's first slot / 2 (Node1 = the top Round 1 match). Only real nodes: 7 single, 14 double (writing past
// the screen's real slots crashed in S2).
void set_node(int node, int state)
{
	const int nodes = g_type == int(tcore::kSingle) ? 7 : 14;
	if (!g_screen || node < 0 || node >= nodes || state < 0 || state > 2)
		return;
	gb::fn<void(__fastcall *)(uintptr_t, int, int)>(0x4E91E0)(g_screen, node, state);
}
// ---- the online lobby's own bracket looks (author 2026-11-24; the lobby's table fill 0x4293C0 .. 0x429629):
//  - prize corner: 0x4E9270(screen, number text, false) -> $PrizeMoneyAmount, formatted by the game
//  - box state per slot: 0x4E9390(screen, idx, state), labels [screen+0x490]: 0 Battle, 1 Battle_Wait, 2 Battle_Select,
//    3 Select, 4 Unfixed, 5 Unfixed_to_Win (played), 6 Win, 7 Lose, 8 Offline, 9 Retire, 10 Empty (the lobby uses 6 / 7
//    by the match result) - the round score's box colour belongs to the slot's look
//  - character portrait per slot: 0x4E90D0(screen, idx, char id; < 0 = none) (Rep_TOU_CH_ICON_mc, image from the
//    screen's own char -> icon map)
//  idx = the name slot (as $PlayerName<idx+1>; author's test 2026-11-24: a node-based index mixed up double elimination);
//  single: 15 (slot 14 = the champion), double: 28. Never past them (S2: garbage paths after the real ones crashed).
void set_prize(int g)
{
	if (!g_screen)
		return;
	const std::string t = std::to_string(g);
	gb::fn<void(__fastcall *)(uintptr_t, const char *, bool)>(0x4E9270)(g_screen, t.c_str(), false);
}
int idx_count() { return g_type == int(tcore::kSingle) ? 15 : 28; }
void set_state(int idx, int state)
{
	if (g_screen && idx >= 0 && idx < idx_count() && state >= 0 && state <= 10)
		gb::fn<void(__fastcall *)(uintptr_t, int, int)>(0x4E9390)(g_screen, idx, state);
}
// The movie has 8 account pictures, one per PLAYER (Rep_AccountIcon0..7 - the online lobby's 8 members); each box shows
// one of them with its frame "PL<player>" ("Off" = none). Dev log 2026-11-24: a picture filed as box 8+ was refused, so
// later-round boxes showed black or someone else's. 0x4E8F70 uses one number for both, so it is done here in two steps:
// 0x458380(movie, texture, "Rep_AccountIcon<player>") (SetExternalTexture) and 0x453E70(movie, box path, frame).
void set_avatar(int idx, int player, uintptr_t tex) // tex 0 = the empty slot
{
	if (!g_screen || idx < 0 || idx >= idx_count() || player < 0 || player > 7)
		return;
	uint64_t mv = 0, path = 0;
	if (!t7::rd(g_screen + 0x978, mv) || !mv || !t7::rd(g_screen + 0x5E8 + uintptr_t(idx) * 8, path) || !path)
		return;
	char name[32], frame[16];
	snprintf(name, sizeof name, "Rep_AccountIcon%d", player);
	snprintf(frame, sizeof frame, "PL%d", player);
	const bool ok = tex && gb::fn<bool(__fastcall *)(uintptr_t, uintptr_t, const char *)>(0x458380)(uintptr_t(mv), tex, name);
	gb::fn<void(__fastcall *)(uintptr_t, uintptr_t, const char *)>(0x453E70)(uintptr_t(mv), uintptr_t(path), ok ? frame : "Off");
}
void set_icon(int idx, int ch, bool skin = false, bool moku = false) // skin: in the character's special skin; moku: played as Mokujin (2026-12-23)
{
	if (!g_screen || idx < 0 || idx >= idx_count())
		return;
	gb::fn<void(__fastcall *)(uintptr_t, int, int)>(0x4E90D0)(g_screen, idx, ch);
	if (moku && ch >= 0 && skapi::g_moku_bracket)
		skapi::g_moku_bracket(g_screen, idx);
	else if (skin && ch >= 0 && skapi::g_bracket)
		skapi::g_bracket(g_screen, idx, ch);
}
void fill(const tcore::Bracket &b, const std::vector<std::string> &names)
{
	if (!g_screen)
		return;
	for (const tcore::Match &x : b.m)
		for (const tcore::Side &sd : x.s)
		{
			set_name(sd.slot, sd.entrant >= 0 && sd.entrant < int(names.size()) ? names[sd.entrant] : "");
			set_rounds(sd.slot, x.done() && !x.bye ? std::to_string(sd.rounds) : "");
		}
	if (b.champion_slot >= 0)
		set_name(b.champion_slot, b.champion >= 0 && b.champion < int(names.size()) ? names[b.champion] : "");
}

} // namespace tscreen

// ---- the chat box (W2 step 4b, 2026-11-23): a game-wide singleton C = [exe+0x34D65C8] (created at boot by 0x3EC0F0
// through the factory 0x3EA780; ctor 0x4874E0, main coroutine 0x488D70). The online lobbies drive it with flags:
//   +0x2C0 = open request (the coroutine: show the movie 0x459550(C+0x70, true), open 0x489CF0, then +0x2BF = open)
//   +0x2C4 = layout, copied to +0x2B8 on open (state_lobby 0x42C1CD uses 1; the warm-up fight overlay 0x426C04 uses 4)
//   +0x2C8 = close request (close 0x4889E0, hide the movie), +0x2C9 = reset the scroll, +0x2BD = typing allowed
// Messages: the movie's _root.AddComment through the result-Invoke 0x450DE0(C+0x70, method, result, args, 6) with six
// strings (icon "Off", name colour "Blue", username, text colour "White", language "us", text) - author's lobby trace.
namespace tchat {

constexpr uintptr_t kChat = 0x34D65C8, kInvokeR = 0x450DE0;
uintptr_t obj() { uint64_t c = 0; return t7::rd(t7::exe_base() + kChat, c) ? uintptr_t(c) : 0; }
void put8(uintptr_t a, uint8_t v) { *reinterpret_cast<volatile uint8_t *>(a) = v; }
bool open_now() { uint8_t o = 0; const uintptr_t c = obj(); return c && t7::rd(c + 0x2BF, o) && o; }
void open(int layout = 1)
{
	if (const uintptr_t c = obj())
	{
		*reinterpret_cast<volatile int32_t *>(c + 0x2C4) = layout;
		put8(c + 0x2BD, 0); // read-only: Ghost Tournament chat cannot be typed into
		put8(c + 0x2C9, 1); // fresh scroll
		put8(c + 0x2C0, 1);
	}
}
void close()
{
	if (const uintptr_t c = obj())
		put8(c + 0x2C0, 0), put8(c + 0x2C8, 1), put8(c + 0x2BD, 1);
}
// The message styles are the chat's own tables (0x487690): icons Off / PL0-7 / System, name colours Blue / Green /
// Yellow, text colours White / White / Yellow - a System message = the "!" icon, yellow name and text (author's
// screenshots of a real online tournament 2026-11-23: orange "!" icon, yellow text, no name)
void add(const std::string &name, const std::string &text, bool system = false)
{
	const uintptr_t c = obj();
	if (!c || !open_now() || text.empty())
		return;
	const std::string t = text.substr(0, 60); // the game's own input limit (author's trace)
	const char *v[6] = { system ? "System" : "Off", system ? "Yellow" : "Blue", system ? "" : name.c_str(), system ? "Yellow" : "White", "us",
		t.c_str() };
	hud::GfxValue args[6], result;
	for (int i = 0; i < 6; ++i)
		args[i].type = 6, args[i].data = uintptr_t(v[i]);
	gb::fn<bool(__fastcall *)(uintptr_t, const char *, hud::GfxValue *, hud::GfxValue *, int)>(kInvokeR)(c + 0x70, "_root.AddComment", &result, args, 6);
}

void clear() // the movie's own _root.ClearAllComments (as 0x488920 does): a fresh chat per tournament
{
	const uintptr_t c = obj();
	if (!c || !open_now())
		return;
	hud::GfxValue result;
	gb::fn<bool(__fastcall *)(uintptr_t, const char *, hud::GfxValue *, hud::GfxValue *, int)>(kInvokeR)(c + 0x70, "_root.ClearAllComments", &result, nullptr, 0);
}

} // namespace tchat

// ---- the Congratulations screen (W2 step 6, 2026-11-23): SW_UI_OnlineTournament_Congratulations. The lobby's
// state_commendation (0x42B560 -> 0x42BB18) creates it with the factory 0x424790(task list, &data) (ctor 0x4E95E0),
// data = { std::string tournament name, int (a points value from 0x422BE0), int 5 }, waits for +0x20 (loaded), plays
// it with 0x4EE590 (+0x23 = 1), waits for +0x21 (finished) and removes it (0x556440). The two numbers' meaning is not
// known yet (first test shows what they display).
namespace tcongrats {

// The factory TAKES the data: it ends with the string destructor 0x24DCD0 on it (author's test 2026-11-23: a 16-character
// name in our std::string - our heap - was freed by the game's allocator and crashed). So the string is built in the
// game's own layout with a buffer from the game's allocator 0x9C9D70 (short names live inline, as in any std::string).
struct GameString { union { char buf[16]; char *ptr; }; uint64_t size, cap; };
struct Data { GameString name; int32_t a, b; };
static_assert(sizeof(GameString) == 0x20 && offsetof(Data, a) == 0x20);
uintptr_t g_obj = 0, g_owner = 0;
bool create(const std::string &name, int a, int b)
{
	if (g_obj)
		return true;
	g_owner = tscreen::owner();
	if (!g_owner)
		return false;
	Data d{};
	d.name.size = name.size();
	if (name.size() < 16)
		std::memcpy(d.name.buf, name.c_str(), name.size() + 1), d.name.cap = 15;
	else
	{
		d.name.ptr = reinterpret_cast<char *>(gb::fn<void *(__fastcall *)(size_t)>(0x9C9D70)(name.size() + 1));
		if (!d.name.ptr)
			return false;
		std::memcpy(d.name.ptr, name.c_str(), name.size() + 1), d.name.cap = name.size();
	}
	d.a = a, d.b = b;
	logf("tourney: end - Congratulations factory call");
	g_obj = gb::fn<uintptr_t(__fastcall *)(uintptr_t, Data *)>(0x424790)(g_owner + 0x50, &d); // frees d.name itself
	logf("tourney: Congratulations screen %p (%d, %d)", (void *)g_obj, a, b);
	return g_obj != 0;
}
bool flag(int off) { uint8_t v = 0; return g_obj && t7::rd(g_obj + off, v) && v; }
bool loaded() { return flag(0x20); }
void play() { if (g_obj) *reinterpret_cast<volatile uint8_t *>(g_obj + 0x23) = 1; }
bool finished() { return flag(0x21); }
void remove()
{
	if (g_obj && tscreen::owner() == g_owner)
		gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(0x556440)(g_owner + 0x50, g_obj);
	g_obj = 0;
}

} // namespace tcongrats

// ---- the lobby's banners (author 2026-11-24): SW_UI_OnlineTournament_Obi, as COnlineTournamentLobby's
// call_obi_tournament_start (0x4259B0) / call_obi_round_start (0x4256C0) play them: factory 0x4249A0(task list, &data)
// (ctor 0x4EB8F0 COPIES the data), wait +0x20 (loaded), play 0x4EE590, wait +0x21 (finished), remove 0x556440.
// data: +0 variant (0 = start: Obi_Start_mc, $Title + $FightMoney + the fixed key tom_msg_177 "The Tournament
// Begins"; 1 = a round: Obi_Common_mc, $CommonCall = the text at +0x30), +8 title (std::string), +0x28 language index
// (0x2AFDD0), +0x2C prize, +0x30 round text (std::string), +0x50 the round text is a localisation key, +0x54 frames (180).
// Round keys (the game's own texts, dev log 2026-11-24): tom_msg_186 Round 1, 187 Round 2, 188 Loser's Round 1, 189
// Loser's Round 2, 190 Loser's Round 3, 191 Semi Finals, 291 Loser's Final, 293_a Final, 192 Grand Final.
namespace tobi {

struct Data
{
	uint8_t round; uint8_t pad0[7];
	tcongrats::GameString title;
	int32_t lang, prize;
	tcongrats::GameString text;
	uint8_t is_key; uint8_t pad1[3];
	int32_t frames;
};
static_assert(offsetof(Data, title) == 8 && offsetof(Data, lang) == 0x28 && offsetof(Data, prize) == 0x2C &&
	offsetof(Data, text) == 0x30 && offsetof(Data, is_key) == 0x50 && offsetof(Data, frames) == 0x54);

void set_gs(tcongrats::GameString &g, const std::string &v) // the game's std::string layout, long text on its heap
{
	g = {};
	g.size = v.size();
	if (v.size() < 16)
		std::memcpy(g.buf, v.c_str(), v.size() + 1), g.cap = 15;
	else if ((g.ptr = reinterpret_cast<char *>(gb::fn<void *(__fastcall *)(size_t)>(0x9C9D70)(v.size() + 1))))
		std::memcpy(g.ptr, v.c_str(), v.size() + 1), g.cap = v.size();
	else
		g.size = 0, g.cap = 15;
}
const char *round_key(const std::string &round)
{
	static const std::pair<const char *, const char *> k[] = { { "Round 1", "tom_msg_186" }, { "Round 2", "tom_msg_187" },
		{ "Loser's Round 1", "tom_msg_188" }, { "Loser's Round 2", "tom_msg_189" }, { "Loser's Round 3", "tom_msg_190" },
		{ "Semi Finals", "tom_msg_191" }, { "Loser's Final", "tom_msg_291" }, { "Final", "tom_msg_293_a" },
		{ "Grand Final", "tom_msg_192" } };
	for (const auto &[r, key] : k)
		if (round == r)
			return key;
	return nullptr;
}
struct Banner { bool start; std::string round; int prize; };
std::deque<Banner> g_queue;
uintptr_t g_obj = 0, g_owner = 0;
bool g_played = false;
ULONGLONG g_t0 = 0;

std::set<std::string> g_shown;  // rounds whose banner has played to the end (this tournament)
std::string g_cur;              // the round of the banner up now ("" = the start banner)
ULONGLONG g_hold = 0;           // no new banner before this tick (the bracket is not fully visible yet)

void push_start(int prize) { g_queue.push_back({ true, "", prize }); }
bool busy() { return g_obj != 0 || !g_queue.empty(); }
void push_round(const std::string &round) { if (round_key(round)) g_queue.push_back({ false, round, 0 }); }
bool shown(const std::string &round) { return !round_key(round) || g_shown.count(round) != 0; }
void hold_until(ULONGLONG t) { g_hold = (std::max)(g_hold, t); }
void reset() { g_shown.clear(), g_hold = 0; } // a new tournament
// the banners not played to the end (queued, or cut off) are returned: they are announced again later (author's test
// 2026-11-24: "Round 2" / "Semi Finals" were never seen)
std::vector<std::string> clear()
{
	std::vector<std::string> left;
	if (g_obj && !g_cur.empty())
		left.push_back(g_cur);
	for (const Banner &b : g_queue)
		if (!b.start)
			left.push_back(b.round);
	if (g_obj && tscreen::owner() == g_owner)
		gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(0x556440)(g_owner + 0x50, g_obj);
	g_obj = 0, g_queue.clear(), g_cur.clear();
	return left;
}
int lang_index()
{
	uint64_t o = 0;
	int32_t i = 0;
	return t7::rd(t7::exe_base() + 0x34CE450, o) && o && t7::rd(uintptr_t(o) + 0x3E0F0, i) ? i : 0;
}
// game thread, every bracket tick: true while a banner is up (the bracket waits, as the lobby does)
bool tick()
{
	const ULONGLONG now = GetTickCount64();
	if (g_obj)
	{
		uint8_t loaded = 0, done = 0;
		t7::rd(g_obj + 0x20, loaded), t7::rd(g_obj + 0x21, done);
		if (loaded && !g_played)
			gb::fn<void(__fastcall *)(uintptr_t)>(0x4EE590)(g_obj), g_played = true;
		if ((g_played && done) || now - g_t0 > 12000)
		{
			if (!done)
				logf("tourney: banner did not finish in 12 s - removed");
			if (tscreen::owner() == g_owner)
				gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(0x556440)(g_owner + 0x50, g_obj);
			if (!g_cur.empty())
				g_shown.insert(g_cur);
			g_obj = 0, g_cur.clear();
		}
		return true;
	}
	if (g_queue.empty())
		return false;
	if (now < g_hold) // the bracket is not fully visible yet (author's test 2026-11-24: banners played under the black /
		return true;  // the bracket's fly-in after a match and were never seen) - the bracket waits too
	const Banner b = g_queue.front();
	g_queue.pop_front();
	g_owner = tscreen::owner();
	if (!g_owner)
		return false;
	Data d{};
	d.round = b.start ? 0 : 1;
	set_gs(d.title, b.start ? ttext::get("banner_title") : std::string()); // W5 5.10 B: by name (tourney_text.hpp)
	d.lang = lang_index(), d.prize = b.prize;
	set_gs(d.text, b.start ? "" : round_key(b.round));
	d.is_key = b.start ? 0 : 1, d.frames = 180;
	g_obj = gb::fn<uintptr_t(__fastcall *)(uintptr_t, Data *)>(0x4249A0)(g_owner + 0x50, &d);
	g_played = false, g_t0 = now, g_cur = b.start ? std::string() : b.round;
	logf("tourney: banner %s %p", b.start ? "The Tournament Begins" : b.round.c_str(), (void *)g_obj);
	return g_obj != 0;
}

} // namespace tobi

// ---- the results screen after Congratulations (author 2026-11-25): SW_UI_OnlineTournament_Result
// (SwfOnlineTournamentResult), as COnlineTournamentLobby::state_ranking_table (0x42C3C0) / state_total_result (0x42C5D0):
// factory 0x424AA0(task list, &cfg{int timer?, int variant, byte}) - total result {120, 5} (the 120 s next-tournament
// countdown is run by the lobby each frame, so it stays still here) -> wait +0x20 (loaded) -> 0x4ED1C0 -> a data block
// (ctor 0x424C60, filled like set_result_window_data 0x42AA00) -> apply 0x4EE5A0(screen, &block) -> clear 0x426DB0 ->
// play 0x4EE590(screen, 0) -> input once +0x24 -> close 0x4EED30 -> wait +0x21 -> remove 0x556440. Block: +8 title
// (std::string), +0x30 int, +0x38 text (the lobby: tom_msg_207); 8 entries of 0xE8 from +0x60: +0 member id (u16, 0 =
// none), +4 int, +8 name, +0x30 placement ("1".."8"), +0x58 rank title, +0x80 prize text, +0xA8 picture texture,
// +0xBC / +0xC0 ints, +0xC8 a second name. Dtor 0x425040. Strings set with the game's assign 0x251340 (its heap).
namespace tresult {

struct Row { std::string name; int place; uintptr_t tex; bool me; };
uintptr_t g_obj = 0, g_owner = 0;
int g_phase = 0; // 0 none, 1 loading, 2 shown (input once +0x24), 3 closing
ULONGLONG g_t0 = 0;
std::vector<Row> g_rows;

void assign(uintptr_t str, const std::string &v)
{
	gb::fn<void(__fastcall *)(uintptr_t, const char *, size_t)>(0x251340)(str, v.c_str(), v.size());
}
std::string text_of(const char *key)
{
	uint64_t tbl = 0;
	if (!t7::rd(t7::exe_base() + 0x34CE9E0, tbl) || !tbl)
		return {};
	const uintptr_t t = gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *)>(0x333D90)(uintptr_t(tbl), key);
	char b[128] = {};
	if (t)
		t7::safe_copy(b, t, sizeof b - 1);
	return b;
}
bool create(std::vector<Row> rows)
{
	if (g_obj || !(g_owner = tscreen::owner()))
		return false;
	// {timer seconds, variant 5 = total result}: the screen closes itself when its timer runs out (author's test 2026-11-25:
	// everything went after 120 s) - a day, so only A closes it
	struct Cfg { int32_t a, b, c; } cfg{ 86400, 5, 0 };
	g_obj = gb::fn<uintptr_t(__fastcall *)(uintptr_t, Cfg *)>(0x424AA0)(g_owner + 0x50, &cfg);
	g_rows = std::move(rows), g_phase = g_obj ? 1 : 0, g_t0 = GetTickCount64();
	logf("tourney: results screen %p", (void *)g_obj);
	return g_obj != 0;
}
void apply()
{
	alignas(16) static uint8_t blk[0x800];
	std::memset(blk, 0, sizeof blk);
	const uintptr_t b = uintptr_t(blk);
	gb::fn<void(__fastcall *)(uintptr_t)>(0x424C60)(b);
	assign(b + 8, ttext::get("results_title")); // W5 5.10 B: by name (tourney_text.hpp)
	assign(b + 0x38, text_of("tom_msg_207"));
	for (int i = 0; i < int(g_rows.size()) && i < 8; ++i)
	{
		const Row &r = g_rows[i];
		const uintptr_t e = b + 0x60 + uintptr_t(i) * 0xE8;
		*reinterpret_cast<uint16_t *>(e) = uint16_t(i + 1);
		*reinterpret_cast<int32_t *>(e + 4) = 1; // the row's frame: 0 Off, 1 Normal, 2 Disabled (author's test: 0 hid every row but ours)
		assign(e + 8, r.name);
		assign(e + 0x30, std::to_string(r.place));
		assign(e + 0xC8, r.name);
		*reinterpret_cast<uintptr_t *>(e + 0xA8) = r.tex;
	}
	gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(0x4EE5A0)(g_obj, b);
	gb::fn<void(__fastcall *)(uintptr_t)>(0x426DB0)(b);
	gb::fn<void(__fastcall *)(uintptr_t)>(0x425040)(b);
}
void remove()
{
	if (g_obj && tscreen::owner() == g_owner)
		gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(0x556440)(g_owner + 0x50, g_obj);
	g_obj = 0, g_phase = 0;
}
void hide_parts(); // below
// game thread; a = A pressed this frame. Returns true while the screen is up.
bool tick(bool a)
{
	if (!g_obj)
		return false;
	uint8_t loaded = 0, ready = 0, done = 0;
	t7::rd(g_obj + 0x20, loaded), t7::rd(g_obj + 0x24, ready), t7::rd(g_obj + 0x21, done);
	const ULONGLONG now = GetTickCount64();
	if (g_phase == 1 && loaded)
	{
		gb::fn<void(__fastcall *)(uintptr_t)>(0x4ED1C0)(g_obj);
		apply();
		gb::fn<void(__fastcall *)(uintptr_t, uint8_t)>(0x4EE590)(g_obj, 0);
		g_phase = 2, g_t0 = now;
		hide_parts();
		logf("tourney: results screen shown");
	}
	static ULONGLONG last_hide = 0;
	if (g_phase == 2 && now - last_hide > 200)
		last_hide = now, hide_parts();
	else if (g_phase == 1 && now - g_t0 > 10000)
		return logf("tourney: results screen did not load"), remove(), false;
	else if (g_phase == 2 && a && (ready || now - g_t0 > 1500))
	{
		gb::fn<void(__fastcall *)(uintptr_t)>(0x4EED30)(g_obj);
		g_phase = 3, g_t0 = now;
		logf("tourney: results screen closing (ready flag %d)", int(ready));
	}
	else if (g_phase == 3 && (done || now - g_t0 > 4000))
	{
		logf("tourney: results screen %s", done ? "closed" : "close timed out - removed");
		remove();
		return false;
	}
	return true;
}
bool shown() { return g_phase == 2; }
bool closing() { return g_phase == 3; } // A was taken: its close animation runs (author 2026-11-29: the parked bracket closes with it)
// what the Ghost Tournament leaves out of each row (author 2026-11-25): fight money, rank title ("Beginner") and rank
// badge, chest icons. Shrunk to nothing (row parts from the movie, t7-jukebox/tools/gfx_dump.py); again every 200 ms while
// up, in case the rows' animation places them anew.
void hide_parts()
{
	uint64_t w = 0;
	if (!g_obj || !t7::rd(g_obj + 0xBD0, w) || !w)
		return;
	static const char *rows[] = { "1st", "2nd", "3rd", "4th", "5th", "6th", "7th", "8th" };
	static const char *parts[] = { "DT_FIGHT_MONEY_mc", "DT_POSITION_mc", "Rep_RNK_S_mc", "Icon_Treasure_01_mc",
		"Icon_Treasure_02_mc", "Icon_Treasure_03_mc" };
	for (const char *r : rows)
		for (const char *p : parts)
		{
			char path[96];
			snprintf(path, sizeof path, "_root.Win_%s_mc.%s", r, p);
			hud::DisplayInfo di;
			if (hud::clip_info(uintptr_t(w), path, di, 0) && (hud::di_d(di, 0x18) != 0 || hud::di_d(di, 0x20) != 0))
				hud::di_d(di, 0x18) = 0, hud::di_d(di, 0x20) = 0, hud::clip_info(uintptr_t(w), path, di, 0x18);
		}
}

} // namespace tresult

// ---- the player list: NOT used (author's test 2026-11-23). The lobby's list is [[exe+0x34D0B80] + 0x840] (the online
// info object); opening it offline (0x4E23C0: gotoAndStop on its movie [pl+0x7C0], +0x24 = 1; close 0x4E10A0) showed
// only its selection cursor - its panels are filled from the network session. The bracket shows the names.
