// v2.0 W6 Build 1 (approved 2026-12-06): the secret boss herself in the real boss fight - BOTH builds.
// What the dev test bench (secret_lab.hpp) proved over 6b steps 1-3 + sounds, moved here so the real fight and the
// bench run the same code:
//  - her moveset file (t7ghost\machine\machine_moveset.bin = the converted TKM2 file) on the boss side (either side:
//    secret::g_cpu_side), read once a session (tkm_load.hpp) and put on again whenever the game gives the fighter its
//    own moveset back; her requirement numbers rewritten for T7 (rules::build; S1: her own conditions answered through a
//    redirect in the game's requirement evaluator, rules::hook) and her damage x1.2 (author 2026-12-06:
//    the original mode's multiplier, measured live: every first hit = 1.2 x the stored value)
//  - her AI = her own stance rows (ai_tick: phase / arm / pattern variables, armour breaks at 85 / 65 / 45 % of her
//    bar, the turn commits); the Ghost AI brain, the warm-up animations and the CPU's inputs stay off her side
//  - full armour, the Rage Art rule, the K.O. rule (fighter)
//  - her sounds (secret_sound.hpp) and the fight's music (machine\special.mp3 + its loops file, played by the
//    built-in Jukebox from her intro to the end of the result screen)
//  - the round's edges (author 2026-12-06): round 1 starts with her intro (move 332, then 287); a round the player
//    wins = her K.O. collapse (210), timed to end as the K.O. part ends (the cut to the next round); she wins a round
//    or the time runs out = she stands still; she wins the match = her win pose (334) in the win-pose part.
// Offline only (Ghost Battle's boss fight; the bench: offline fights). The boss's name is never written anywhere.
#pragma once

namespace boss {

constexpr uintptr_t kPhaseAt = 0x34CD4E0 + 0x14;
constexpr int kIntro = 332, kIntroEnd = 287, kStand = 113, kFight = 114, kWinPose = 334;
constexpr int kKoPartMs = 2980; // battle phase 5 (the K.O.) lasts 2.98 s (the research notes 7.2, measured 2026-12-06)

// who plays her: 0 nobody, 1 the dev bench (P2), 2 the real boss fight
std::atomic<int> g_who{ 0 }, g_side{ -1 };
uint64_t g_set = 0; // the moveset she plays from
tkm::Set g_file;    // the real fight's copy (read once)
int g_file_state = 0; // 0 not read, 1 read, -1 failed
std::atomic<bool> g_ai{ false }, g_armour{ false };
constexpr int kKoMove = 210;         // her K.O. animation (author 2026-12-06, ADDITIONAL 2: move 210)
std::atomic<bool> g_ko_now{ false };  // dev F1 (kept by the author): K.O. her this round
std::atomic<bool> g_music{ false };   // the fight's song is playing (the Jukebox)
int g_ko_ms = 1267; // how long 210 runs (76 frames at 60 fps; measured when it plays)

uintptr_t fighter_at(int side) { return t7::exe_base() + (side ? t7::kLiveP2 : t7::kLiveP1); }
// her side: the bench's armour checkbox also works without the file (P2)
int side() { return g_who ? g_side.load() : 1; }
uintptr_t me() { return fighter_at(side() > 0 ? 1 : 0); }
uintptr_t opp() { return fighter_at(side() > 0 ? 0 : 1); }
bool offline_fight()
{
	int mode = 0;
	uint64_t lobby = 0;
	t7::rd(t7::exe_base() + t7::kGameMode, mode), t7::rd(t7::exe_base() + 0x34CEEF8, lobby);
	return mode != t7::kModeOnline && mode != t7::kModeReplay && lobby == 0;
}
int phase() { return t7::read_global(kPhaseAt); }
bool ours()
{
	uint64_t cur = 0;
	return g_who && g_side >= 0 && g_set && offline_fight() && t7::rd(me() + 0x1520, cur) && cur == g_set;
}
// main.cpp decode_hook / warmup.hpp: this fighter is her (her AI drives it)
bool owns(int idx) { return g_ai && idx == g_side && ours(); }
bool force(int id)
{
	uint64_t at = 0, cnt = 0;
	if (!ours() || !t7::rd(uintptr_t(g_set) + 0x150 + 16 * tkm::kMove, at) || !t7::rd(uintptr_t(g_set) + 0x158 + 16 * tkm::kMove, cnt) || id < 0 ||
		uint64_t(id) >= cnt)
		return false;
	*reinterpret_cast<volatile int *>(me() + 0x1D4) = 99999;
	*reinterpret_cast<volatile uint64_t *>(me() + 0xDA0) = at + uint64_t(id) * tkm::kSize[tkm::kMove];
	return true;
}
// her move as an index into OUR file's move table, from the current move's address (+0x218)
int cur_id()
{
	uint64_t at = 0, cnt = 0, cur = 0;
	if (!g_set || g_side < 0 || !t7::rd(uintptr_t(g_set) + 0x150 + 16 * tkm::kMove, at) || !t7::rd(uintptr_t(g_set) + 0x158 + 16 * tkm::kMove, cnt) ||
		!t7::rd(me() + 0x218, cur) || cur < at)
		return -1;
	const uint64_t i = (cur - at) / tkm::kSize[tkm::kMove];
	return i < cnt ? int(i) : -1;
}
// The scene-done flag (RE 2026-12-06, exe 0x6DF5C0 / 0x6DF440 / 0x6DF200): a fighter's intro / win-pose scene is over
// when its scene CAMERA has played out - camera +0xC48 (first part), then +0xC4C (second part), then the game sets bit 0x1
// of fighter +0xC40; the intro (phase 1) and win-pose (phase 8) handlers move on when it is set (else only Start does).
// Build 1 set the bit itself when her scene move ended. Build 2 (2026-12-06): her scene moves start her own cameras
// (see cameras() / fix_scenes), so the game sets it when her camera ends; ours is only a fallback 20 frames after her
// move ended, logged as "native" / "forced" (scene_end).
constexpr int kSceneGrace = 20;
// Build 2a test (2026-12-06): her camera plays, but through a path that does not set the flag (log: always "forced"),
// and the late flag brought the judder back. So, as in Build 1, the flag goes up during her move's last 3 frames
// (the cut lands on her last frame); the 20-frame fallback stays.
constexpr int kIntroLen = 139, kWinLen = 250; // her intro's / win pose's last frame
bool scene_bit() { uint32_t v = 0; return t7::rd(me() + 0xC40, v) && (v & 1); }
void scene_done() { *reinterpret_cast<volatile uint32_t *>(me() + 0xC40) |= 1; }
// once a frame after her scene move ended (n = frames since): the fallback + the log
void scene_end(int n, const char *what)
{
	if (n == 1)
		logf("secret ai: her %s ended - the game's scene-done flag is %s", what, scene_bit() ? "set (her camera ended: native)" : "not set yet");
	if (n == kSceneGrace && !scene_bit())
		scene_done(), logf("secret ai: her %s - scene-done flag forced (her camera did not end it)", what);
}

// ---------------------------------------------------------------- her scene cameras (Build 2)
// machine/machine_cameras.bin = a T7 camera bank (MOTA) written by tools/w6_cameras.py from her stored cameras: 0 intro,
// 1 lose pose, 2 win pose (raw 0xC8 animations, the layout of T7's own). It goes into her moveset's camera list slot 8
// = fighter +0x14A0 bank (attach copies it); the move property 0x8439 = N sets fighter +0xC48 = N, and the scene code
// (exe 0x6DF5C0) plays camera N of that bank, then sets the scene-done flag when it ends. Read once, never freed.
uint64_t cameras()
{
	static int state = 0;
	static uint64_t bank = 0;
	if (state)
		return bank;
	state = -1;
	FILE *f = _wfopen((g_dir + L"machine\\machine_cameras.bin").c_str(), L"rb");
	if (!f)
		return logf("secret: no camera bank file - her scenes use the game's cameras"), 0;
	fseek(f, 0, SEEK_END);
	const long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	uint8_t *m = n > 0x14 && n < (1 << 24) ? static_cast<uint8_t *>(VirtualAlloc(nullptr, size_t(n), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) : nullptr;
	const bool ok = m && fread(m, 1, size_t(n), f) == size_t(n) && memcmp(m, "MOTA", 4) == 0;
	fclose(f);
	if (!ok)
		return logf("secret: the camera bank file is not readable"), 0;
	state = 1, bank = uint64_t(m);
	logf("secret: camera bank read (%u cameras, %ld bytes)", *reinterpret_cast<uint32_t *>(m + 0xC), n);
	return bank;
}
void set_idle(int id) { *reinterpret_cast<volatile uint16_t *>(uintptr_t(g_set) + 0x98 + 2) = uint16_t(id); }

// ---------------------------------------------------------------- her file, made fit for T7 (once per loaded copy)
// Her stance moves 114-117 hold the CPU decision rows (research/w6b_recon.md section 8). The converted file keeps old
// requirement numbers in them. Two rewrites of the LOADED copy are kept and can be chosen (the old one only if the rules hook fails):
// THE OLD TABLE (6b step 3 .. S1, author-tested, kept as the fallback):
//   161 -> 225  CPU / player switch                      262 -> 543  chance: random(param) == 0
//   74 / 75 / 76 -> 85 / 86 / 87  opponent position class (+0x740 == 1 / 3 / 2; author-confirmed sides)
//   55 -> 67    opponent crouching
//   210 / 211 / 212 -> 330 / 331 / 332  arm flags = "variable == param" on +0x910 / +0x914 / +0x918 (WE write them)
//   175 -> 348  her 0-4 "pattern" value = variable +0x92C (WE write it)
//   139 (own HP < param, absolute points) -> 0 always true: the armour breaks are timed by US on the health PERCENT
//   (85 / 65 / 45 % of her bar), through the phase variable +0x90C that her rows test with 329 (== 1 / 2 / 3)
//   properties inside requirement lists 0x807C (phase store), 0x8175 (stance re-route), 0x8143 (part switch) -> 0.
// 161 = 1 (CPU rows) is always true (nobody else ever plays this file); in her three turn rows it becomes our gate
// 347 = "variable +0x928 == 0" (ai_tick holds it at 1 around a turn's end).
// HER ORIGINAL RULES (S1, 2026-12-08; the project log "S1.0 recon" + "S1 Build A"): the conditions the original evaluates
// differently from any T7 test get private numbers 900-918, answered by rules::answer() through a redirect in the
// game's requirement evaluator (rules::hook); exact native equivalents stay native (35 / 36, 54 -> 66, 55 -> 67, 108 ->
// 126, 44, 74-76 -> 85-87; corrected: 45 counter hit -> 130 (the converter had 47 "on block"), 50 opponent attacking
// -> 62 "opponent's current attack has damage"). Rows that must stay closed for now get a gate in front (their own copy
// of the condition list): laser 165 (S6), neck laser 169 (S5, author 2026-12-08), side-effect rows (option 0x101,
// Build B).
int g_brk = 0, g_pattern = 0, g_pat_t = 0, g_ai_last = -1, g_ai_frames = 0;
int32_t g_ai_opp_hp = -1;
namespace rules
{
constexpr uint32_t kChance = 900, kDiff = 901, kHpBelow = 902, kHpAtLeast = 903, kPhase = 904, kHandL = 905, kHandR = 906, kLaser = 907,
				   kSwitch = 908 /* 908..916 = the original's 253..261: mod 2..10 */, kLoop = 917, kGate = 918, kFirst = 900, kLast = 918;
constexpr uint32_t kEnd = 881; // T7's end of a requirement list
// S3.8 (2026-12-09): her 139 -> 138 row (rule 196, "+0x6B8 <= 1"): in every recording 139 went back to 138 after 4
// frames - the original re-arms the barrage's hit that way (139 itself can't hit): the loop row answers true.
// Gates: laser 165 rows open (S6), neck laser 169 rows open (S5); the side-effect rows (option 0x101) stay closed - the
// mod does phase-4 speed, the stomp wave and walking itself (rules::speed / stomp / walk).
std::atomic<int> g_hand[2] = { 0, 0 }, g_laser{ 0 }; // hand fired L / R, laser used this round (her move events)
// S3a fix (author 2026-12-09: her hands came back in the round-end idle and the win pose - 113 writes the flags 0 there
// too): what her MODEL shows - a hand gone stays gone until the next round really starts (round_reset), [left, right]
std::atomic<int> g_hand_gone[2] = { 0, 0 };
std::atomic<int> g_rocket_req[2] = { 0, 0 }; // S3b: a hand was just fired [left, right] -> proj::tick launches its rocket
std::atomic<uint32_t> g_other{ 0 };                  // asked for another fighter (answered false)
std::atomic<int> g_hook{ 0 };                        // 0 not tried, 1 in place, 2 installed but off, -1 failed
uint32_t g_sw = 0;                                   // her own value in the rotating switch (the original's +0x1F4), new each round
uint64_t g_rng = 0x9E3779B97F4A7C15ull;
uint32_t rnd()
{
	g_rng ^= g_rng << 13, g_rng ^= g_rng >> 7, g_rng ^= g_rng << 17;
	return uint32_t(g_rng >> 20);
}
// her health in per mille of HER bar (the scaled max: the breaks at 850 / 650 / 450 = the author's 85 / 65 / 45 %)
int hp_permille()
{
	int32_t mx = 0;
	if (!t7::rd(me() + 0x14FC, mx) || mx <= 0)
		return 1000;
	return int(int64_t(health_get(me())) * 1000 / mx);
}
// called from the stub in the game's requirement evaluator (game thread) for ids 900-918 only. self = the fighter whose
// rows are checked (rsi), opp = the other one (r14), param = the row's value. Answers only for her; else false = what
// the game answers for any unknown id.
uint8_t answer(uintptr_t self, uintptr_t opp, uint32_t id, uint32_t param)
{
	(void)opp;
	if (self != me() || !ours())
	{
		if (g_other.fetch_add(1, std::memory_order_relaxed) < 3)
			logf("secret: rules - id %u asked for fighter %llX (hers is %llX, on her file %d) - answered false", id, (unsigned long long)self,
				(unsigned long long)me(), int(ours()));
		return 0;
	}
	switch (id)
	{
	case kChance: // per mille, rolled each time the row is reached (CPU_CONDITIONS.md: rand & 0xFFF < value * 4096 / 1000)
		return uint8_t((rnd() & 0xFFF) < param * 4096 / 1000);
	case kDiff: // the CPU difficulty: always the highest, 4 (author's decision 3)
		return uint8_t(param == 4);
	case kHpBelow:
		return uint8_t(hp_permille() < int(param));
	case kHpAtLeast:
		return uint8_t(hp_permille() >= int(param));
	case kPhase: // 1 at the start, +1 at each armour break
		return uint8_t(param == uint32_t(g_brk + 1));
	case kHandL:
		return uint8_t(param == uint32_t(g_hand[0].load()));
	case kHandR:
		return uint8_t(param == uint32_t(g_hand[1].load()));
	case kLaser:
		return uint8_t(param == uint32_t(g_laser.load()));
	case kLoop: // barrage loop counter (S3.8): true as in every recording (139 -> 138 after 4 frames)
		return 1;
	case kGate: // 165 (chest laser) and 169 (neck laser) open; 1 (side-effect rows) and anything else closed
		return uint8_t(param == 165 || param == 169);
	default:
		if (id >= kSwitch && id < kSwitch + 9) // (frame counter + her own value) mod N == value; 908 flips every frame
			return uint8_t((uint32_t(g_ai_frames) + g_sw) % (id - kSwitch + 2) == param);
		return 0;
	}
}
void round_reset()
{
	g_hand[0] = 0, g_hand[1] = 0, g_laser = 0;
	g_hand_gone[0] = 0, g_hand_gone[1] = 0;
	g_sw = rnd() & 0xFFFF;
}

// ---- the two rewrites of one loaded copy
struct Ent { uint32_t *e; uint32_t o[2], n[2]; }; // an entry, its old-table and its new value
struct Row { uint64_t *req; uint64_t was, gated; };  // a gated row's requirement pointer
struct Book
{
	std::vector<Ent> ents;
	std::vector<Row> rows;
	std::unique_ptr<uint32_t[]> pool; // the gated rows' own lists: gate entry + the row's entries (new values) + end
	int mode = -1;                    // applied: 0 old table, 1 her rules
};
std::map<uint64_t, Book> g_books;
void old_map(uint32_t c, uint32_t v, bool turn, uint32_t *out)
{
	static const uint32_t map[][2] = { { 161, 225 }, { 262, 543 }, { 74, 85 }, { 75, 86 }, { 76, 87 }, { 55, 67 }, { 210, 330 }, { 211, 331 },
		{ 212, 332 }, { 175, 348 }, { 139, 0 }, { 0x807C, 0 }, { 0x8175, 0 }, { 0x8143, 0 } };
	out[0] = c, out[1] = v;
	if (turn)
		return void((out[0] = 347, out[1] = 0));
	if (c == 161 && v == 1)
		return void((out[0] = 0, out[1] = 0));
	for (const auto &m : map)
		if (c == m[0])
			return void((out[0] = m[1], out[1] = m[1] ? v : 0));
}
void new_map(uint32_t c, uint32_t v, bool turn, uint32_t *out)
{
	static const uint32_t own[][2] = { { 262, kChance }, { 175, kDiff }, { 139, kHpBelow }, { 138, kHpAtLeast }, { 329, kPhase }, { 210, kHandL },
		{ 211, kHandR }, { 212, kLaser }, { 196, kLoop } };
	static const uint32_t native[][2] = { { 161, 225 }, { 74, 85 }, { 75, 86 }, { 76, 87 }, { 55, 67 }, { 47, 130 }, { 50, 62 } };
	out[0] = c, out[1] = v;
	if (turn)
		return void((out[0] = 347, out[1] = 0));
	if (c == 161 && v == 1)
		return void((out[0] = 0, out[1] = 0));
	if (c >= 253 && c <= 261)
		return void(out[0] = kSwitch + (c - 253));
	if (c == 0x807C || c == 0x8175 || c == 0x8143)
		return void((out[0] = 0, out[1] = 0));
	for (const auto &m : own)
		if (c == m[0])
			return void(out[0] = m[1]);
	for (const auto &m : native)
		if (c == m[0])
			return void((out[0] = m[1], out[1] = (c == 47 || c == 50) ? 0 : v));
}
void apply(Book &b, bool on)
{
	for (Ent &x : b.ents)
		x.e[0] = on ? x.n[0] : x.o[0], x.e[1] = on ? x.n[1] : x.o[1];
	for (Row &r : b.rows)
		*reinterpret_cast<volatile uint64_t *>(r.req) = on ? r.gated : r.was;
	b.mode = on;
}
// once per loaded copy: record both rewrites, build the gated rows' lists, apply the mode in force
int build(uint64_t G, int *gated)
{
	uint64_t at = 0, cnt = 0, cat = 0, ccnt = 0;
	if (!G || !t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kReq, at) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kReq, cnt) || cnt > 100000 ||
		!t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kCancel, cat) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kCancel, ccnt) || ccnt > 100000)
		return -1;
	Book &b = g_books[G];
	b = Book{};
	auto ent = [at](uint64_t i) { return reinterpret_cast<uint32_t *>(at + i * 8); };
	std::vector<uint8_t> turn(size_t(cnt), 0); // 161 = 1 within the list after a side test (74 / 75 / 76) = the turn gate
	for (uint64_t i = 0; i < cnt; ++i)
		if (ent(i)[0] == 74 || ent(i)[0] == 75 || ent(i)[0] == 76)
			for (uint64_t j = i + 1; j < cnt && j < i + 8 && ent(j)[0] != kEnd; ++j)
				if (ent(j)[0] == 161 && ent(j)[1] == 1)
				{
					turn[size_t(j)] = 1;
					break;
				}
	std::vector<uint32_t> nv(size_t(cnt) * 2); // every entry's new value (the gated copies take them)
	for (uint64_t i = 0; i < cnt; ++i)
	{
		uint32_t *e = ent(i);
		Ent x{ e, {}, {} };
		old_map(e[0], e[1], turn[size_t(i)] != 0, x.o), new_map(e[0], e[1], turn[size_t(i)] != 0, x.n);
		nv[size_t(i) * 2] = x.n[0], nv[size_t(i) * 2 + 1] = x.n[1];
		if (x.o[0] != e[0] || x.o[1] != e[1] || x.n[0] != e[0] || x.n[1] != e[1])
			b.ents.push_back(x);
	}
	// rows to gate: side-effect rows (no take bit, bit 0x100), and taken rows going to 165 / 169
	struct G2 { uint64_t *req; uint64_t first, n; uint32_t gate; };
	std::vector<G2> todo;
	size_t words = 0;
	for (uint64_t i = 0; i < ccnt; ++i)
	{
		const uintptr_t c = uintptr_t(cat + i * 40);
		uint64_t *req = reinterpret_cast<uint64_t *>(c + 8);
		const uint16_t to = *reinterpret_cast<uint16_t *>(c + 0x24), opt = *reinterpret_cast<uint16_t *>(c + 0x26);
		// (test 1: "!(opt & 0x40) && (opt & 0x100)" also caught 60 rows of option 0x110 - only the side-effect form 0x101)
		const uint32_t gate = opt == 0x101 ? 1u : (opt & 0x40) && (to == 165 || to == 169) ? uint32_t(to) : 0u;
		if (!gate || *req < at || *req >= at + cnt * 8 || (*req - at) % 8)
			continue;
		const uint64_t first = (*req - at) / 8;
		uint64_t n = 0;
		while (first + n < cnt && ent(first + n)[0] != kEnd)
			++n;
		if (first + n >= cnt)
			continue; // no end entry: leave the row alone
		todo.push_back({ req, first, n, gate });
		words += size_t(n + 2) * 2;
	}
	b.pool.reset(new uint32_t[words ? words : 2]);
	size_t w = 0;
	for (const G2 &g : todo)
	{
		uint32_t *list = b.pool.get() + w;
		list[0] = kGate, list[1] = g.gate;
		for (uint64_t k = 0; k < g.n; ++k)
			list[2 + k * 2] = nv[size_t(g.first + k) * 2], list[3 + k * 2] = nv[size_t(g.first + k) * 2 + 1];
		list[2 + g.n * 2] = kEnd, list[3 + g.n * 2] = ent(g.first + g.n)[1];
		w += size_t(g.n + 2) * 2;
		b.rows.push_back({ g.req, *g.req, uint64_t(list) });
	}
	if (gated)
		*gated = int(b.rows.size());
	apply(b, g_hook != -1);
	return int(b.ents.size());
}

// ---- the redirect in the game's requirement evaluator (exe 0x6F5490; the project log "S1.0 recon"): ids above 875 take the
// `ja` at 0x6F55C2 to "false" (0x6F56E5); while her fight is on that jump goes to our stub instead (our own page,
// allocated within rel32 reach of the exe). Ids 900-918 get rules::answer() in bl, then the
// evaluator's own end (0x6F56E7, returns bl); every other id goes to 0x6F56E5 exactly as before. No game moveset has
// ids above 875, so for every other fighter and mode nothing changes; outside her fight the jump is the game's own.
constexpr uintptr_t kJa = 0x6F55C2, kFalse = 0x6F56E5, kDone = 0x6F56E7;
uintptr_t g_tramp = 0;
int32_t g_rel_orig = 0, g_rel_ours = 0;
bool hook_make()
{
	const uintptr_t base = t7::exe_base();
	static const uint8_t want[] = { 0x41, 0x81, 0xFA, 0x6B, 0x03, 0x00, 0x00, 0x0F, 0x87, 0x1D, 0x01, 0x00, 0x00 }; // cmp r10d, 0x36B; ja 0x6F56E5
	if (std::memcmp(reinterpret_cast<void *>(base + kJa - 7), want, sizeof want) != 0)
		return logf("secret: rules - unexpected code at the requirement evaluator; her original rules are off (the old table stays)"), false;
	// Build A test 1 (author, 2026-12-08: "redirect: FAILED"): the exe has no int3 run long enough (functions sit 16
	// bytes apart). So the stub page itself is placed within reach of a rel32 jump: the first free 64 KB slot below the
	// exe's image (then above it), at most ~1.9 GB away.
	const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
	const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(base + dos->e_lfanew);
	const uintptr_t img_end = base + nt->OptionalHeader.SizeOfImage, from = base + kJa + 6;
	void *page = nullptr;
	for (uintptr_t a = (base - 0x10000) & ~uintptr_t(0xFFFF); !page && a > 0x10000 && from - a < 0x70000000; a -= 0x10000)
		page = VirtualAlloc(reinterpret_cast<void *>(a), 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	for (uintptr_t a = (img_end + 0xFFFF) & ~uintptr_t(0xFFFF); !page && a - from < 0x70000000; a += 0x10000)
		page = VirtualAlloc(reinterpret_cast<void *>(a), 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (!page)
		return logf("secret: rules - no memory near the game's code for the stub; her original rules are off (the old table stays)"), false;
	// our stub (absolute addresses inside)
	uint8_t code[96];
	size_t n = 0;
	auto b = [&](std::initializer_list<uint8_t> l) { for (uint8_t x : l) code[n++] = x; };
	auto d32 = [&](uint32_t v) { std::memcpy(code + n, &v, 4), n += 4; };
	auto d64 = [&](uint64_t v) { std::memcpy(code + n, &v, 8), n += 8; };
	b({ 0x41, 0x81, 0xFA }), d32(kFirst);       // cmp r10d, 900
	b({ 0x0F, 0x82 }); const size_t j1 = n; d32(0); // jb false
	b({ 0x41, 0x81, 0xFA }), d32(kLast);        // cmp r10d, 918
	b({ 0x0F, 0x87 }); const size_t j2 = n; d32(0); // ja false
	b({ 0x48, 0x89, 0xF1 });                    // mov rcx, rsi   (the fighter)
	b({ 0x4C, 0x89, 0xF2 });                    // mov rdx, r14   (the opponent)
	b({ 0x45, 0x89, 0xD0 });                    // mov r8d, r10d  (the id)
	b({ 0x41, 0x89, 0xF9 });                    // mov r9d, edi   (the value)
	b({ 0x48, 0x83, 0xEC, 0x20 });              // sub rsp, 0x20  (rsp is 16-aligned in the evaluator's body)
	b({ 0x48, 0xB8 }), d64(uint64_t(&answer));  // mov rax, answer
	b({ 0xFF, 0xD0 });                          // call rax
	b({ 0x48, 0x83, 0xC4, 0x20 });              // add rsp, 0x20
	b({ 0x88, 0xC3 });                          // mov bl, al
	b({ 0x48, 0xB8 }), d64(base + kDone);       // mov rax, 0x6F56E7
	b({ 0xFF, 0xE0 });                          // jmp rax
	const size_t f = n;
	b({ 0x48, 0xB8 }), d64(base + kFalse);      // false: mov rax, 0x6F56E5
	b({ 0xFF, 0xE0 });                          // jmp rax
	const int32_t r1 = int32_t(f - (j1 + 4)), r2 = int32_t(f - (j2 + 4));
	std::memcpy(code + j1, &r1, 4), std::memcpy(code + j2, &r2, 4);
	DWORD old = 0;
	std::memcpy(page, code, n);
	VirtualProtect(page, 4096, PAGE_EXECUTE_READ, &old);
	FlushInstructionCache(GetCurrentProcess(), page, n);
	g_tramp = uintptr_t(page);
	std::memcpy(&g_rel_orig, reinterpret_cast<void *>(base + kJa + 2), 4);
	g_rel_ours = int32_t(int64_t(g_tramp) - int64_t(from));
	logf("secret: rules - stub ready (%lld MB from the game's code)", (long long)(int64_t(g_tramp) - int64_t(from)) / (1 << 20));
	return true;
}
// in place only while her fight / the bench is on (frame(), game thread). The jump's 4-byte target is aligned: one write.
void hook(bool want)
{
	if (g_hook == -1 || (want ? g_hook == 1 : g_hook != 1))
		return;
	if (want && g_hook == 0 && !hook_make())
		return void(g_hook = -1);
	const uintptr_t at = t7::exe_base() + kJa + 2;
	DWORD old = 0;
	if (!VirtualProtect(reinterpret_cast<void *>(at), 4, PAGE_EXECUTE_READWRITE, &old))
		return void((g_hook = -1, logf("secret: rules - the evaluator's jump is not writable; her original rules are off")));
	InterlockedExchange(reinterpret_cast<volatile LONG *>(at), want ? g_rel_ours : g_rel_orig);
	VirtualProtect(reinterpret_cast<void *>(at), 4, old, &old);
	FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void *>(at - 2), 6);
	g_hook = want ? 1 : 2;
	logf("secret: rules - the evaluator's redirect %s", want ? "in place" : "removed (the game's own jump)");
}

// ---- Build B (S1.4-S1.6; author 2026-12-08 "Yes, go ahead with Build B"). Active only while her rules are in force
// (the old table, if the rules hook failed, gives the pre-S1 fight back in full). the project log "S1 Build B".
// her own per-move speed changes (bev.dat 0x80BA: slow motion in the breaks 204-208 and the K.O. 210 / lose 209,
// cannon 146 f40-90 x0.25, laser 165 / 166 f120-155 x0.5; author 2026-12-08 "yes play them"). Only on her own fighter
// (17 / 18 / 23 / 24 are reactions the PLAYER plays from her file: not ticked).
constexpr int kWalkFar = 30, kWalkNear = 14; // % of her frames forward is held (walk windows), at >= / < 3.1 m
std::atomic<int> g_speed_now{ 4096 }; // her speed as we last set it (4096 = 1.0)
std::atomic<int> g_walk_dir{ 0 };     // the direction held for her this frame: 1 forward, -1 back (boss::input)
bool hers_now()
{
	auto it = g_books.find(g_set);
	return it != g_books.end() && it->second.mode == 1;
}
// the distance her conditions 35 / 36 test (fighter +0x74C + 4 x the opponent's index +0xD4), mm; -1 unknown
float dist_mm()
{
	uint32_t oi = 0;
	float d = -1;
	if (!t7::rd(opp() + 0xD4, oi) || oi >= 8 || !t7::rd(me() + 0x74C + 4 * oi, d))
		return -1;
	return d;
}
// a property run through the game's own move property executor (exe 0x717750, hooked in ghostbattle.hpp), as if one of
// her moves carried it. Not without the hook's original (that means the executor's code was not what we expect).
bool prop_run(uintptr_t f, uint32_t id, int32_t v)
{
	static bool told = false;
	if (!gb::g_propexec_orig)
	{
		if (!told)
			told = true, logf("secret: rules - no move property executor (speed / stomp wave off)");
		return false;
	}
	const uint32_t pr[4] = { id, uint32_t(v), 0, 0 };
	gb::g_propexec_orig(f, pr, 0, 0);
	return true;
}
// S1.4 her speed: T7 property 0x81D6 "Set Player Speed" (4096 = 1.0; clamped by the fighter's own limits; exe case
// 0x71B331 writes fighter +0x270) = her 0x80BA. Her phase-4 rows (option 0x101, "phase 4 -> 0x80BA 6144") come from
// bev.dat as property 0xF0BA at their frame; every other move start puts 1.0 back.
void set_speed(int v, bool force)
{
	if (!force && v == g_speed_now)
		return;
	int32_t was = 0;
	t7::rd(me() + 0x270, was);
	if (!force && was == v) // (test 1: the game puts 1.0 back at each move start itself)
		return void(g_speed_now = v);
	if (!prop_run(me(), 0x81D6, v))
		return;
	g_speed_now = v;
}
// S1.5 the stomp shock wave (rules section 5; the original's side-effect rows of 156 at frame 148, whose "opponent plays
// my move" 0x80B7 does nothing in T7): an opponent within 9 m on the ground (standing / crouching, not in a hit reaction:
// state +0x264 & 0x407 == 2 / 1, the game's own tests 66 / 67) plays her 157 when she is behind them (their position
// class +0x740 == 2), else 158; bit 4 (T7's own name for it: "opponent is downed", test 126 / 128; 236 starts with a
// floor quake = the bounce of a player lying on the floor) plays 236. Test 1 (author 2026-12-08: a jump was pulled down
// and hit; the state read "standing" in the air): airborne = T7's own test 607 (opponent +0x754 bit 0x40000, or in a hit
// reaction +0x264 bit 0x400) -> no effect, the jump avoids the wave. Through T7's "Force Move on
// Opponent" 0x81D5 (exe 0x749EE0: the reaction comes from her file, as her hits' reactions do). Damage = her reaction
// moves' own start value (0x8050: 10 / 10 / 20, the recorded drops), from the player's health (0 = the K.O.).
void stomp_wave()
{
	if (!hers_now() || phase() != 4)
		return;
	const uintptr_t o = opp();
	const float d = dist_mm();
	uint32_t st = 0, fl = 0;
	int32_t side = -1;
	if (d < 0 || !t7::rd(o + 0x264, st) || !t7::rd(o + 0x754, fl))
		return;
	t7::rd(o + 0x740, side);
	const uint32_t g = st & 0x407;
	const bool air = (fl & 0x40000) || (st & 0x400);
	const int react = d > 9000 || air ? -1 : (g == 2 || g == 1) ? (side == 2 ? 157 : 158) : (st & 4) ? 236 : -1;
	logf("secret ai: stomp wave (156 frame 148): distance %.0f, the player's state %X, flags %X, she is at their side %d -> %s", d, st, fl, side,
		react >= 0 ? (react == 157 ? "reaction 157 (from behind)" : react == 158 ? "reaction 158 (front)" : "reaction 236 (on the floor)")
				   : air ? "no effect (in the air)" : "no effect");
	if (react < 0 || !prop_run(me(), 0x81D5, react))
		return;
	const int32_t dmg = (react == 236 ? 20 : 10) << 16, hp = health_get(o);
	health_set(o, hp > dmg ? hp - dmg : 0);
}
// S1.6 walking: at the highest difficulty her own rows never start a walk; the original's generic CPU held forward
// for her (her stance lists end with "forward -> 118" / "back -> 123", which T7 still has). From her recordings
// (DECISIONS_ALL.csv, normal fights): a walk is 6-8 % of her decisions under 3.1 m, 13-19 % beyond, chosen on her first
// free frame; 118 alone + its stop (72-74 frames) 2 times in 3, else 1-3 more 36-frame loops (forward held through
// frame 36); 1 walk in 40 goes back.
// Test 1 (author 2026-12-08: "she walked to me in midrange sometimes"; log: 1 walk in 265 decisions): only 32 of her
// decisions came from a stance - she picks her next move in the frame an attack ends (the recorded walks too start out
// of attacks: after 133 / 132 / 177 ...), so one roll per stance found too few moments. Now, like the original's generic
// CPU, the direction is held in random windows (10-30 frames) for a share of her frames - 30 % of frames from
// 3.1 m, 14 under; whenever one of her decision points falls inside a window and no attack row comes first, her own
// walk row fires. Held through her attacks too: in her fight moves only her stance / walk rows (114-125) take a bare
// direction (and 114's old turn rows "forward / back + incoming mid / low attack" - her data, the original's generic
// CPU could trigger them the same way).
struct Walk { int state = 0, left = 0, dir = 0; }; // state 0 idle, 1 a window (held), 2 walking
Walk g_walk;
void walk_tick(int move)
{
	if (move < 0 || !hers_now() || phase() != 4)
		return void((g_walk = Walk{}, g_walk_dir = 0));
	const bool walking = move >= 118 && move <= 127;
	if (g_walk.state == 2)
	{
		if (!walking || --g_walk.left <= 0)
			g_walk = Walk{}, g_walk_dir = 0;
		return;
	}
	if (g_walk.state == 1)
	{
		if (move == (g_walk.dir > 0 ? 118 : 123))
		{
			const uint32_t r = rnd() % 100;
			const int loops = r < 72 ? 0 : r < 79 ? 1 : r < 91 ? 2 : r < 97 ? 3 : 5;
			g_walk.state = 2, g_walk.left = 36 * loops + 20;
		}
		else if (--g_walk.left <= 0)
			g_walk = Walk{}, g_walk_dir = 0; // the window passed without a decision point
		return;
	}
	if (walking)
		return;
	const float d = dist_mm();
	const int c = d < 0 ? 0 : d >= 3100 ? kWalkFar : kWalkNear;
	// a window starts with q = c / (20 (100 - c)) a frame: mean length 20 -> held c % of the frames
	if (c <= 0 || (c < 100 && int64_t(rnd() % 1000000) * 20 * (100 - c) >= int64_t(c) * 1000000))
		return;
	g_walk = Walk{ 1, 10 + int(rnd() % 21), d < 3100 && rnd() % 40 == 0 ? -1 : 1 };
	g_walk_dir = g_walk.dir;
}

// ---- her move events (machine\bev.dat, tools/w6b/mkevents.py from the delivered move properties): ticked like her
// sounds; Build A acts on the hand / laser flags, Build B on the phase-4 speed (0xF0BA) and the stomp wave
struct Ev { uint16_t frame, prop; int32_t value; };
std::vector<std::vector<Ev>> g_ev;
int g_ev_state = 0;
void events_load(const std::wstring &dir)
{
	g_ev_state = -1;
	FILE *f = _wfopen((dir + L"machine\\bev.dat").c_str(), L"rb");
	if (!f)
		return void(logf("secret: rules - machine\\bev.dat not found (hand / laser flags stay 0)"));
	uint32_t head[2] = {};
	bool ok = fread(head, 4, 2, f) == 2 && std::memcmp(head, "BEV1", 4) == 0 && head[1] < 100000;
	for (uint32_t i = 0; ok && i < head[1]; ++i)
	{
		uint16_t e[4];
		int32_t v = 0;
		ok = fread(e, 2, 4, f) == 4 && fread(&v, 4, 1, f) == 1;
		if (ok && e[0] < 4096)
		{
			if (g_ev.size() <= e[0])
				g_ev.resize(size_t(e[0]) + 1);
			g_ev[e[0]].push_back({ e[1], e[2], v });
		}
	}
	fclose(f);
	if (!ok)
		return void((g_ev.clear(), logf("secret: rules - machine\\bev.dat is damaged")));
	g_ev_state = 1;
	logf("secret: rules - %u move events read", head[1]);
}
// S7a (2026-12-10; the project log "S7 research"): the target game has the original's own numbers for camera shakes (0x8001-0x8004
// = shake presets 3-6), the ground dust 0x800B and the quake 0x800F (common effects 0xE / 0xF at the fighter's floor
// spot), and the same sound-cue scheme (her 0x81E4 / 0x81E5 = its 0x84C4 / 0x84C6, value category << 24 | cue: its
// own shared sounds). Her events (bev.dat; mkevents.py keeps only the shared cues - no voice tables, author
// 2026-12-10) replay through its own executor at the original frames. Category 12 (gun-frame cues) is not played
// (author 2026-12-11: they sound wrong). S8.1: category 9 (footsteps) is kept (author-tested).
// intro flash (author 2026-12-12: "a slightly dim white light ... flashing at the camera" as she lands): her intro's
// quake 0x800F at frame 22 = the target game's common effect 0xF at her feet, seen from inside by her low, close scene
// camera (frame capture: a curtain of white-green streaks 0.37-0.55 s). In her scenes (intro 332, lose pose 333, win
// pose 334) the ground effects 0x800B / 0x800F are skipped; shakes and sounds stay; fights unchanged.
void fx_run(uint32_t id, int32_t v)
{
	if (hers_now())
		prop_run(me(), id, v);
}
void act(int move, const Ev &e)
{
	if (e.prop >= 0x8001 && e.prop <= 0x8004)
		return fx_run(e.prop, 0);
	if (e.prop == 0x800B || e.prop == 0x800F)
	{
		if (move != kIntro && move != 333 /* kLosePose */ && move != kWinPose)
			fx_run(e.prop, 0);
		return;
	}
	if (e.prop == 0x81E4 || e.prop == 0x81E5)
	{
		if ((uint32_t(e.value) >> 24) != 12)
			fx_run(e.prop == 0x81E4 ? 0x84C4 : 0x84C6, e.value);
		return;
	}
	if (e.prop == 0xF0BA)
	{
		if (hers_now() && g_brk >= 3)
			set_speed(e.value, true);
		return;
	}
	if (e.prop == 0x80BA) // her own speed changes (author 2026-12-08: play them)
	{
		if (hers_now())
			set_speed(e.value, true);
		return;
	}
	std::atomic<int> *flag = e.prop == 0x805F ? &g_hand[0] : e.prop == 0x8062 ? &g_hand[1] : e.prop == 0x8065 ? &g_laser : nullptr;
	if (!flag || flag->load() == e.value)
		return;
	*flag = e.value;
	if (e.value != 0 && flag != &g_laser)
		g_hand_gone[flag == &g_hand[0] ? 0 : 1] = 1, g_rocket_req[flag == &g_hand[0] ? 0 : 1] = 1;
	logf("secret ai: %s = %d (move %d frame %d)", e.prop == 0x805F ? "left hand fired" : e.prop == 0x8062 ? "right hand fired" : "laser used", e.value,
		move, e.frame);
}
// every game frame: her move in OUR file (-1 = she is not on it) and its timer
void events_tick(const std::wstring &dir, int move, int frame)
{
	static int last_move = -1, last_frame = 0;
	if (move < 0)
		return void((last_move = -1, walk_tick(-1)));
	if (g_ev_state == 0)
		events_load(dir);
	const bool fresh = move != last_move || frame < last_frame; // a new move, or the same one again (a stance loops)
	const int from = fresh ? 0 : last_frame;
	if (fresh) // S1.4: 1.0 again unless this move sets its own speed at its first frame (phase-4 row / her own speed)
	{
		bool fast = false;
		if (hers_now() && size_t(move) < g_ev.size())
			for (const Ev &e : g_ev[move])
				fast |= e.frame == 1 && ((e.prop == 0xF0BA && g_brk >= 3) || e.prop == 0x80BA);
		if (!fast)
			set_speed(4096, false);
	}
	if (g_ev_state > 0 && size_t(move) < g_ev.size() && frame - from <= 30) // (99999 = a forced move's end: nothing)
		for (const Ev &e : g_ev[move])
			if (e.frame > from && e.frame <= frame)
				act(move, e);
	if (move == 156 && from < 148 && frame >= 148 && frame - from <= 30)
		stomp_wave(); // S1.5
	walk_tick(move); // S1.6
	last_move = move, last_frame = frame;
}
// frame(): the mode in force for the copy she plays from (her rules; the old table if the hook failed)
void mode_tick()
{
	auto it = g_books.find(g_set);
	if (it == g_books.end())
		return;
	const bool want = g_hook != -1;
	if (it->second.mode != int(want))
	{
		apply(it->second, want);
		logf("secret: rules - %s", want ? "her original rules" : "the old table (as before S1)");
	}
}
} // namespace rules
// her damage x1.2 (author 2026-12-06), rounded: 5 -> 6, 12 -> 14, 20 -> 24, 30 -> 36 (the live values of ADDITIONAL 2)
// S8.11 (author 2026-12-12): "a further x1.2 on top of the existing one" for her hits and her weapons, NOT for the two
// lasers (a fixed share of the bar): 6 -> 7, 14 -> 17, 24 -> 29, 36 -> 43; the weapons' exact values through dmg12().
constexpr int dmg12(int v) { return (v * 12 + 5) / 10; }
int scale_damage(uint64_t G)
{
	uint64_t at = 0, cnt = 0;
	if (!G || !t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kHit, at) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kHit, cnt) || cnt > 100000)
		return -1;
	int n = 0;
	for (uint64_t i = 0; i < cnt; ++i)
	{
		uint32_t &d = *reinterpret_cast<uint32_t *>(at + i * tkm::kSize[tkm::kHit] + 8);
		if (d > 0 && d < 10000)
			d = uint32_t(dmg12(dmg12(int(d)))), ++n;
	}
	return n;
}
// Second test (2026-12-06): her intro and her win pose never ended by themselves (Start skipped both). T7 forces the
// alias 0x8000 move at the intro, at each round start and at the win pose, and waits until the fighter is back in its
// 0x8001 stance. In her file 0x8000 is 286, the old game's router: with T7's requirement numbers it sent her to a human
// round-end pose (106 -> 107, a loop), and her intro / poses end in 287, a stance that loops on itself. In the loaded
// copy every cancel of 286 now goes to 0x8001 (113; we start her intro / poses ourselves) and 332 / 333 / 334 end in
// 0x8001 instead of 287.
// Second test (2026-12-06, evening): still hung (the intro fell back to our round call; the win pose fallback below sent
// the game into an endless "final round" - the phase function knows no 36). Every T7 intro / win-pose move carries the
// extra property 0x8069 (frame 0x8001, value 0; intros also 0x8196 = 1) - hers have no properties at all. Her scene
// moves get those lists (static, ours; 12-byte entries, ended by zeros).
// Build 2: + her scene camera. Tries 1-2 (0x8439 / 0x808A -> fighter +0xC48) never played: that two-part camera is
// battle phase 10's (0x6DF5C0), and in the property executor (switch 0x7198AC, tools/re/w6b/propsw.py) 0x8439 is a
// no-op. Every live T7 intro / win pose carries 0x84C2 = 0x4000 + N (with 0x84CB = 0): its case 0x718AF6 calls
// 0x740A70(fighter, 0, value >> 8, N) - thought to be the scene camera (it is not: see her scene camera below). Her bank is in both camera slots (8 and 9).
// Try 3 did nothing either - none of these lists ever ran: the per-frame walker of move +0x80 (exe 0x7233B0; current
// move = fighter +0x220) reads the frame word as 0x4000 = from frame N on, 0x2000 = up to frame N, 0x8000 = SKIPPED
// (those run when the game itself starts the move - we start her scene moves by setting the move directly), else
// exactly frame N. So her entries use frame 1 (the move's first frame).
constexpr uint32_t kCamProp = 0x84C2, kCamFlag = 0x84CB, kF1 = 1;
// (0x8069 / 0x8196 dropped: they never ran in any build so far and their effect is unknown)
const uint32_t kIntroProps[] = { kF1, kCamFlag, 0, kF1, kCamProp, 0x4000, 0, 0, 0 };
const uint32_t kLoseProps[] = { kF1, kCamFlag, 0, kF1, kCamProp, 0x4001, 0, 0, 0 };
const uint32_t kWinProps[] = { kF1, kCamFlag, 0, kF1, kCamProp, 0x4002, 0, 0, 0 };
const uint32_t kPoseProps[] = { 0, 0, 0 };
int fix_scenes(uint64_t G)
{
	uint64_t at = 0, cnt = 0, mv = 0, mcnt = 0;
	if (!G || !t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kCancel, at) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kCancel, cnt) ||
		!t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kMove, mv) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kMove, mcnt) || mcnt < 335)
		return -1;
	const uint16_t router = *reinterpret_cast<uint16_t *>(uintptr_t(G) + 0x98);
	int n = 0;
	for (const int m : { int(router), 332, 333, 334 })
	{
		if (m < 0 || uint64_t(m) >= mcnt)
			continue;
		uint64_t c = *reinterpret_cast<uint64_t *>(mv + uint64_t(m) * tkm::kSize[tkm::kMove] + 0x20);
		for (int k = 0; c >= at && c < at + cnt * 40 && k < 64; ++k, c += 40)
		{
			uint16_t &to = *reinterpret_cast<uint16_t *>(c + 0x24);
			const uint64_t cmd = *reinterpret_cast<uint64_t *>(c);
			if (m == int(router) || to == 287)
				to = 0x8001, ++n;
			if (cmd == 0x8000)
				break;
		}
	}
	// author's test 2026-12-06: her win pose began with a drop from the air and ended with a dip through the floor. Her
	// scene moves carry +0x98 = 0x02000101 (converted); T7's intros / win poses all have 0x203 - her poses get that
	// (the intro keeps its own: approved as it is).
	for (const int m : { 333, 334 })
		*reinterpret_cast<uint32_t *>(mv + uint64_t(m) * tkm::kSize[tkm::kMove] + 0x98) = 0x203, ++n;
	for (const int m : { 332, 333, 334, 209 })
	{
		uint64_t &props = *reinterpret_cast<uint64_t *>(mv + uint64_t(m) * tkm::kSize[tkm::kMove] + 0x80);
		props = uint64_t(m == 332 ? kIntroProps : m == 333 ? kLoseProps : m == 334 ? kWinProps : kPoseProps), ++n;
	}
	return n;
}
// S6 (author 2026-12-10: "one hit only"): her laser 165 and its on-hit follow-up 166 lose their own short-range hit
// (move +0xA0 / +0xA4 = first / last active frame -> 0, as the game's non-attacks); the beam's hit (proj::chest_tick)
// is the only one, its damage set exactly. 166 then never plays (165 runs on through the same animation).
int laser_own_hit_off(uint64_t G)
{
	uint64_t mv = 0, mcnt = 0;
	if (!G || !t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kMove, mv) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kMove, mcnt) || mcnt < 167)
		return -1;
	int n = 0;
	for (const int m : { 165, 166 })
	{
		uint32_t *a = reinterpret_cast<uint32_t *>(mv + uint64_t(m) * tkm::kSize[tkm::kMove] + 0xA0);
		if (a[0] || a[1])
			logf("secret: laser move %d - own hit frames %u-%u off (the beam hits instead)", m, a[0], a[1]), a[0] = 0, a[1] = 0, ++n;
	}
	return n;
}
// S8.1 (author 2026-12-11: "she sometimes plays Jack-7's voice lines with some attacks"): 48 of her moves (the attacks
// 131-199, 47, 48) list the voice clip 0x20003E7 in their move voice-clip list (move +0x78 -> MovesetInfo table kVoice,
// 4-byte entries, a list ends with 0xFFFFFFFF), which the game plays at the move's start. A clip's top byte is its
// category; 2 / 3 = the character's own voice table = the HOST's voice on her slot. In the loaded copy each such clip
// is cut: the list's last one becomes its end, one in the middle (none in her file) becomes 0 (nothing played).
// Her other clips (shared sounds, categories 1 / 6 / 7) stay.
int strip_voices(uint64_t G)
{
	uint64_t at = 0, cnt = 0;
	if (!G || !t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kVoice, at) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kVoice, cnt) || cnt > 100000)
		return -1;
	uint32_t *v = reinterpret_cast<uint32_t *>(at);
	int n = 0, mid = 0;
	for (uint64_t i = 0; i < cnt; ++i)
		if (v[i] != 0xFFFFFFFFu && ((v[i] >> 24) == 2 || (v[i] >> 24) == 3))
		{
			const bool last = i + 1 < cnt && v[i + 1] == 0xFFFFFFFFu;
			v[i] = last ? 0xFFFFFFFFu : 0, ++n, mid += !last;
		}
	if (mid)
		logf("secret: %d of her host-voice clips sat mid-list (set to 0)", mid);
	return n;
}
// S8.2 (author 2026-12-12: the front-leg charge and the wall stomp never hit): a move's +0x9C = 4 point ids = 2 attack
// segments (the fighter update 0x729420 -> 0x73A730 per id -> fighter +0xE50; the test 0x6DB400 / 0x6DB050 needs a
// segment to pass through one of the player's hurt cylinders - segments have no radius). Her original's ids 0x36 /
// 0x37 = her LEFT / RIGHT FRONT FOOT (tools/w6m/s82_points.py: the wall stomp 201 hit Leo 2.0-2.9 m ahead where only
// her front feet are), but in T7 they are its rear ankles - 10 cm (0x728E73 / 0x728EB0) = under her body. In the
// loaded copy 0x36 -> 0x15 / 0x37 -> 0x14 = the slots her front feet ride since M4 (21 L_Toe = OPT672, 20 R_Toe =
// OPT682; plain bone positions, no per-id nudge). Moves: charge 170-177, wall stomp 201 / 202, punches 142-145 and
// 183-199.
namespace pts {
// Test 1 (author 2026-12-12): the punches (142-145, 183-199) go back to their old points ("restore the previous
// hitbox behavior of the rapid fire punches"); the charge and the wall stomp keep the front feet and reach ~1 m further
// (kReachMm: each active segment's end farthest from her waist moves that far out, horizontally, in the hit test
// hook below - the records are rebuilt every frame); the charge finisher 173 / 177 is blocked like the rapid-fire
// finisher 199: its reaction row 24 gets row 27's block move 227 (stagger, free at frame 49; was 226, 43), crouch
// block 225 and block pushback.
struct E { void *p; int n; uint64_t orig, fix; int group; };
std::map<uint64_t, std::vector<E>> g_ents;
std::map<uint64_t, int> g_state; // per copy: bit 0 points written, bit 1 block written
constexpr int kReachMm = 1000; // author-tested S8.2 (+1 m)
bool reach_move(int m) { return (m >= 170 && m <= 177) || m == 201 || m == 202; }
uint32_t remap(uint32_t v)
{
	uint32_t o = 0;
	for (int k = 0; k < 4; ++k)
	{
		uint32_t b = (v >> (8 * k)) & 0xFF;
		b = b == 0x36 ? 0x15 : b == 0x37 ? 0x14 : b;
		o |= b << (8 * k);
	}
	return o;
}
uint64_t get(const E &e) { return e.n == 2 ? *static_cast<uint16_t *>(e.p) : e.n == 4 ? *static_cast<uint32_t *>(e.p) : *static_cast<uint64_t *>(e.p); }
void put(const E &e, uint64_t v)
{
	if (e.n == 2) *static_cast<volatile uint16_t *>(e.p) = uint16_t(v);
	else if (e.n == 4) *static_cast<volatile uint32_t *>(e.p) = uint32_t(v);
	else *static_cast<volatile uint64_t *>(e.p) = v;
}
int build(uint64_t G)
{
	uint64_t mv = 0, mcnt = 0, ra = 0, rc = 0;
	if (!G || !t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kMove, mv) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kMove, mcnt) || mcnt > 100000 ||
		!t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kReact, ra) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kReact, rc))
		return -1;
	std::vector<E> &v = g_ents[G];
	v.clear();
	for (uint64_t m = 0; m < mcnt; ++m)
	{
		uint32_t *h = reinterpret_cast<uint32_t *>(mv + m * tkm::kSize[tkm::kMove] + 0x9C);
		if (reach_move(int(m)) && remap(*h) != *h)
			v.push_back(E{ h, 4, *h, remap(*h), 0 });
	}
	const int np = int(v.size());
	if (rc > 27)
	{
		uint8_t *to = reinterpret_cast<uint8_t *>(ra + 24 * tkm::kSize[tkm::kReact]), *from = reinterpret_cast<uint8_t *>(ra + 27 * tkm::kSize[tkm::kReact]);
		const uint16_t tb = *reinterpret_cast<uint16_t *>(to + 0x64), fb = *reinterpret_cast<uint16_t *>(from + 0x64);
		if (tb == 226 && fb == 227)
			v.push_back(E{ to + 0x64, 2, tb, fb, 1 }), v.push_back(E{ to + 0x66, 2, *reinterpret_cast<uint16_t *>(to + 0x66), *reinterpret_cast<uint16_t *>(from + 0x66), 1 }),
				v.push_back(E{ to + 0x30, 8, *reinterpret_cast<uint64_t *>(to + 0x30), *reinterpret_cast<uint64_t *>(from + 0x30), 1 });
		else
			logf("secret S8.2: reaction rows 24 / 27 not as expected (block %u / %u) - the charge finisher's block left as is", tb, fb);
	}
	g_state[G] = 0;
	return np;
}
void apply(uint64_t G)
{
	auto it = g_ents.find(G);
	if (it == g_ents.end())
		return;
	const int want = 3; // front-foot hit points + the charge finisher's block stagger (S8.2, author-tested)
	int &st = g_state[G];
	if (st == want)
		return;
	for (const E &e : it->second)
		put(e, (want >> e.group) & 1 ? e.fix : e.orig);
	logf("secret S8.2: front-foot hit points %s, charge finisher block %s", want & 1 ? "ON" : "off", want & 2 ? "stagger (227)" : "original (226)");
	st = want;
}
// the game's attack test (exe 0x6DA680(attacker, victim): reads the attacker's +0xE50 segments, +0x788 = how many are
// active now) - for HER charge / wall stomp in their active frames, each segment's end farthest (horizontally) from
// her waist hurt centre (+0xF10 record 11, the same space) is moved kReachMm further out first. Marked per segment
// so a second call in the same frame does not move it again.
using TestFn = uint64_t (*)(uintptr_t, uintptr_t);
TestFn g_test = nullptr;
float g_done[4][4] = {};
uint64_t test_hook(uintptr_t f, uintptr_t v)
{
	uint8_t ns = 0;
	int32_t mid = -1;
	if (f && f == me() && ours() && t7::rd(f + 0x788, ns) && ns && t7::rd(f + 0x350, mid) && reach_move(mid))
	{
		// test 2 (author: "the extra reach slider seems to do nothing"): the first try moved the end away from her waist =
		// mostly SIDEWAYS (her front feet splay 0.8-1.7 m out). Now: along her facing, yaw +0x1B8 (0 faces +z, -pi/2
		// faces -x: forward = (sin, cos)); the end farthest forward along it moves r further forward.
		float W[4] = {}, yaw = 0;
		const float r = float(kReachMm);
		if (r > 0 && t7::safe_copy(W, f + 0xF10 + 11 * 0x20, sizeof W) && t7::rd(f + 0x1B8, yaw))
		{
			const float fx = std::sin(yaw), fz = std::cos(yaw);
			for (int s = 0; s < ns && s < 4; ++s)
			{
				float *B = reinterpret_cast<float *>(f + 0xE50 + 0x30 * s), *A = B + 4;
				float *tip = (A[0] - W[0]) * fx + (A[2] - W[2]) * fz >= (B[0] - W[0]) * fx + (B[2] - W[2]) * fz ? A : B;
				if (std::memcmp(tip, g_done[s], sizeof g_done[s]) == 0)
					continue;
				tip[0] += fx * r, tip[2] += fz * r;
				std::memcpy(g_done[s], tip, sizeof g_done[s]);
			}
		}
	}
	addons::attack_seen(f); // v2.0 (2026-12-24): the plugins' attack lines (interface 2, addons_plugins.hpp) - the segments as the test sees them
	return g_test(f, v);
}
} // namespace pts
void prepare(uint64_t G, const char *tag)
{
	static std::set<uint64_t> done; // each loaded copy once (x1.2 twice would be x1.44)
	if (!G || !done.insert(G).second)
		return;
	int gated = 0;
	const int n = rules::build(G, &gated);
	logf("%s: %d requirement entries with two rewrites (old table / her rules: %s), %d rows gated, %d hit conditions at x1.2 damage, %d scene "
		 "cancels to her stance",
		tag, n, rules::g_hook != -1 ? "her rules" : "old table", gated, scale_damage(G), fix_scenes(G));
	laser_own_hit_off(G);
	logf("%s: %d host-voice clips cut from her moves (S8.1)", tag, strip_voices(G));
	logf("%s: %d moves use the original's front-foot point ids (S8.2)", tag, pts::build(G));
	pts::apply(G);
}

// ---------------------------------------------------------------- her AI (6b step 3, author-tested)
void ai_set(bool on)
{
	if (on && !ours())
		return void(logf("secret ai: the file is not on her fighter"));
	g_ai = on;
	g_armour = on; // the boss rules go with her AI
	if (!g_set)
		return;
	g_brk = 0, g_ai_last = -1, g_ai_frames = 0, g_ai_opp_hp = -1, g_pat_t = 0;
	rules::round_reset();
	set_idle(on ? kFight : kStand);
	if (ours() && phase() == 4)
		force(on ? kFight : kStand);
	logf("secret ai: %s (P%d)", on ? "ON - her stance rows decide" : "off", g_side.load() + 1);
}

// the round's edges (see the top). State per round.
struct Edge
{
	bool fought = false;      // battle phase 4 seen this round
	int end = 0;              // 0 fighting, 1 standing (time out / her round), 2 K.O.'d, 3 she won the match
	ULONGLONG end_t = 0, ko_t = 0;
	int ko = 0;               // 0 waiting, 1 playing, 2 done
	bool pose = false;        // her win pose was started
	bool pose_seen = false;   // ... and seen playing
	int pose_wait = 0, pose_after = 0; // frames waiting for it to show / standing after it
	bool pose_done = false;   // the win-pose part was ended by us (fallback)
	int last_phase = -1;
	ULONGLONG phase_t = 0;
	int intro = 0;            // 0 not yet, 1 playing (forced), 2 over, 3 over + the round call asked for
	int intro_restarts = 0;
	int intro_t = 0;          // her intro's timer when last seen
	int intro_after = 0;      // frames since her intro ended, still in the intro phase
	int scene_n = 0;          // frames since her scene move (intro / win pose) ended
} g_edge;
void music_on(const char *why);
void music_off(const char *why);

// ---------------------------------------------------------------- Build 2b: her lose pose (the player won the match)
// Author's answers (A + E): when the player wins the match, her lose pose 333 (camera 1, 299 frames) and then 209 (a
// collapse with one more live-recorded shot = camera 3, 128 frames) play INSTEAD of the player's win pose; the player
// is hidden and silent. RE (2026-12-06): the win-pose part (phase 8, exe 0x6E0A70) ends when EITHER fighter's +0xC40
// bit 0x1 is set (the winner's win-pose scene sets it when it ends) -> the player's win-pose move is replaced by their
// idle on phase 8's first frame (no scene, no win voice) and both bits are kept clear until her sequence is over, then
// set. Hidden: property 0x833E (case 0x71E0C0 -> 0x747240) writes float [fighter +0x1400] +0x508 = value; 0 is written
// each frame and the old value put back when phase 8 ends.
int g_lose = 0;   // 0 off, 1 her lose pose 333, 2 her 209 + camera 3, 3 over (the flag is set)
int g_lose_t = 0; // frames of stage 2
int g_lose_wait = 0;
bool g_lose_seen = false;
constexpr int kLosePose = 333, kAfterLose = 209, kLoseLen = 299;
// S8.7 (2026-12-12): the win-pose part's handler (exe+0x6E0A70) works by the part's frame counter [battle +0x10]: frame
// 5 -> 0x74EE20(2), frame 30 -> 0x6E6750 = the YOU WIN moment (announcer, HUD banner through the HUD manager, result
// object on). Held + replayed by us at the handover, the banner was TAKEN by the HUD and dropped one frame later (its
// tick found the clip at its end label) - four fights, never seen; the game's own call at frame 30 shows it every time
// (reference fights, same session). So the game makes that moment itself: the counter is held below 30 while her lose
// pose plays and set back to 0 at the handover - the player's win pose then has the part's own timeline, as in any fight.
constexpr int kPartHold = 20;
int32_t &part_frame() { return *reinterpret_cast<int32_t *>(t7::exe_base() + warmup::kBattle + 0x10); }
uint64_t g_player_pose = 0; // the player's win-pose move (address in their moveset), taken when it was replaced
int g_player_pose_id = -1, g_pose_n = 0, g_pose_left = 0;
// Author 2026-12-07: the player's win-pose voice played at the start of her lose pose and again with their win pose.
// Not the move's voice clip (+0x78 empty on every scene move): property 0x84C2 = 0x4000 + N, which every T7 intro /
// win pose runs on its first frame (the player's: 0x4009 at phase 8's first frame, in the game's tick before ours).
// While g_mute_pose is on, gb::propexec_hook skips 0x84C2 on the player (mute_scene_voice); it is on from the round's
// end at (possible) match point until their win pose is started after her lose pose.
std::atomic<bool> g_mute_pose{ false };
void player_voices(bool off)
{
	wsnd::g_hold_youwin = off;
	if (!off)
		wsnd::g_held_youwin = 0; // (a held one is posted by the handover itself, before this)
	if (g_mute_pose.exchange(off) != off)
		logf("secret ai: the player's win-pose voice is %s", off ? "held back (round over at match point)" : "free again");
}
// The HUD's round-result banners: exe 0x265660(kind, arg) -> 0x4B8C20(HUD at exe+0x34D6630, kind, arg); kind 7 =
// YouWin_mc (0 Round, 1 ReadyFight, 2 KO, 3 WKO, 4 TimeUp, 5 Perfect, 6 Great, 8 YouLose, 9 Draw). Held like the
// announcer while her lose pose is pending, shown at the handover (author 2026-12-07).
using BannerFn = void(__fastcall *)(int kind, int arg);
BannerFn g_banner_orig = nullptr;
std::atomic<int> g_banner_arg{ -1 };
std::atomic<bool> g_banner_now{ false };
bool banner_now() { return g_banner_now.load(std::memory_order_relaxed); }
void __fastcall banner_hook(int kind, int arg)
{
	if (kind == 7 && g_mute_pose.load(std::memory_order_relaxed))
	{
		g_banner_arg = arg;
		logf("secret ai: the HUD's YOU WIN held back (arg %d)", arg);
		return;
	}
	g_banner_orig(kind, arg);
}
// S8.7 (2026-12-12; author: "the whole sequence plays in full correctly, but the YOU WIN text doesn't display" at
// times): 0x4B8C20 returns WITHOUT showing a banner when qword [exe+0x34D5C48] != 0, or byte [hud +0x2E] == 0, or the
// object [exe+0x34D5B90] has bytes +0x95 and +0x97 set; when it shows one it stores the kind at [hud +0x28]. So the
// held banner is tried again each frame of the player's win pose until the HUD has taken it ([hud +0x28] = 7).
int banner_last()
{
	uint64_t hud = 0;
	int32_t last = -1;
	if (t7::rd(t7::exe_base() + 0x34D6630, hud) && hud)
		t7::rd(uintptr_t(hud) + 0x28, last);
	return last;
}
int g_banner_tries = 0;
void banner_show()
{
	g_banner_now = true;
	const int a = g_banner_arg.load();
	if (a < 0 || !g_banner_orig)
		return;
	g_banner_orig(7, a);
	if (banner_last() == 7)
		g_banner_arg = -1;
	else
		++g_banner_tries;
}
// gb::propexec_hook: skip this property? (0x84C2 / 0x84CB / 0x8243 / 0x829F on the player while their win-pose voice is held back)
// Build 3c (author's test 2026-12-12, player on the right: "Leo's intro pose played instead of [hers]"): in Treasure
// Battle the game plays only P2's intro (player on the left: the CPU's, i.e. hers; on the right: the PLAYER's - also in
// ordinary fights). With her on P1 the player's intro is replaced by their stance (player_stand) and its first-frame
// voice / subtitle / face properties are held, as for the win pose.
// skins.hpp (a skin's own win pose, v2.0 W7 Bruce 2026-12-20): the player's win-pose move once it is handed back (0 before / without)
uint64_t player_pose_now() { return g_lose == 2 ? g_player_pose : 0; }
bool holding_player_intro(uintptr_t f)
{
	return f == opp() && side() == 0 && ours() && phase() == 1 && t7::read_global(warmup::kRound) <= 1;
}
bool mute_scene_voice(uintptr_t f) { return (g_mute_pose.load(std::memory_order_relaxed) && f == opp() && ours()) || holding_player_intro(f); }
bool player_idle()
{
	const uintptr_t o = opp();
	uint64_t G = 0, mv = 0, cnt = 0;
	if (!t7::rd(o + 0x1520, G) || !G || !t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kMove, mv) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kMove, cnt))
		return false;
	uint16_t idle = 0;
	if (!t7::rd(uintptr_t(G) + 0x98 + 2, idle) || idle >= cnt)
		return false;
	uint64_t cur = 0;
	const uint64_t want = mv + uint64_t(idle) * tkm::kSize[tkm::kMove];
	if (t7::rd(o + 0x218, cur) && cur == want)
		return true; // already in it (the game may start their win pose a frame later - checked every frame)
	int32_t mid = -1;
	t7::rd(o + 0x350, mid);
	if (!g_player_pose && cur)
		g_player_pose = cur, g_player_pose_id = mid; // the win pose the game picked: it plays after her lose pose
	logf("secret ai: the player's move %d -> their idle %u", mid, idle);
	*reinterpret_cast<volatile int *>(o + 0x1D4) = 99999;
	*reinterpret_cast<volatile uint64_t *>(o + 0xDA0) = mv + uint64_t(idle) * tkm::kSize[tkm::kMove];
	return true;
}
// Build 3c: the player (P2) into their stance during her intro when she is P1 (the game started their intro)
void player_stand()
{
	const uintptr_t o = opp();
	uint64_t G = 0, mv = 0, cnt = 0, cur = 0;
	uint16_t idle = 0;
	if (!t7::rd(o + 0x1520, G) || !G || !t7::rd(uintptr_t(G) + 0x150 + 16 * tkm::kMove, mv) || !t7::rd(uintptr_t(G) + 0x158 + 16 * tkm::kMove, cnt) ||
		!t7::rd(uintptr_t(G) + 0x98 + 2, idle) || idle >= cnt || !t7::rd(o + 0x218, cur))
		return;
	const uint64_t want = mv + uint64_t(idle) * tkm::kSize[tkm::kMove];
	if (cur == want)
		return;
	static int n = 0;
	int32_t mid = -1;
	t7::rd(o + 0x350, mid);
	if (n < 6)
		++n, logf("secret ai: her intro (she is P1): the player's move %d -> their stance %u (the game gives P2's intro to the player)", mid, idle);
	*reinterpret_cast<volatile int *>(o + 0x1D4) = 99999;
	*reinterpret_cast<volatile uint64_t *>(o + 0xDA0) = want;
}
// Who is shown (dev snapshots 2026-12-07, fight vs her lose pose frames 10 / 60): the game hides the LOSER in phase
// 8 - on her, byte +0x8 went 1 -> 0 and float +0x120C 1.0 -> 0.0 while the visible player kept 1 / 1.0. So during her
// lose sequence she gets 1 / 1.0 and the player 0 / 0.0 each frame; the player's own values come back when it ends.
struct Shown { uintptr_t f = 0; uint8_t b8 = 1; float a = 1.0f; } g_player_shown;
void swap_shown(bool on)
{
	const uintptr_t o = opp(), h = me();
	if (on)
	{
		if (g_player_shown.f != o)
		{
			g_player_shown.f = o;
			t7::rd(o + 0x8, g_player_shown.b8), t7::rd(o + 0x120C, g_player_shown.a);
			uint8_t hb = 0;
			float ha = 0;
			t7::rd(h + 0x8, hb), t7::rd(h + 0x120C, ha);
			logf("secret ai: shown swapped - her +8 %u / +120C %.2f -> 1 / 1, the player's %u / %.2f -> 0 / 0", hb, ha, g_player_shown.b8, g_player_shown.a);
		}
		*reinterpret_cast<volatile uint8_t *>(h + 0x8) = 1, *reinterpret_cast<volatile float *>(h + 0x120C) = 1.0f;
		*reinterpret_cast<volatile uint8_t *>(o + 0x8) = 0, *reinterpret_cast<volatile float *>(o + 0x120C) = 0.0f;
	}
	else if (g_player_shown.f == o && o)
	{
		*reinterpret_cast<volatile uint8_t *>(o + 0x8) = g_player_shown.b8, *reinterpret_cast<volatile float *>(o + 0x120C) = g_player_shown.a;
		logf("secret ai: the player is shown again (%u / %.2f)", g_player_shown.b8, g_player_shown.a);
		g_player_shown = Shown{};
	}
}
bool g_cam_wait = false; // after the handover: the camera animation seen is still the one from before it
int g_bits_seen = 0;
void scene_bits_clear()
{
	uint32_t a = 0, b = 0;
	t7::rd(me() + 0xC40, a), t7::rd(opp() + 0xC40, b);
	if (((a | b) & 1) && g_bits_seen++ < 4)
	{
		int t = 0;
		t7::rd(me() + 0x1D4, t);
		logf("secret ai: her lose pose frame %d - the game set a scene-done flag (hers %u, the player's %u): cleared", t, a & 1, b & 1);
	}
	*reinterpret_cast<volatile uint32_t *>(me() + 0xC40) &= ~1u;
	*reinterpret_cast<volatile uint32_t *>(opp() + 0xC40) &= ~1u;
}
void lose_reset()
{
	if (!g_lose)
		return;
	swap_shown(false);
	player_voices(false);
	g_player_pose = 0, g_player_pose_id = -1, g_pose_n = 0, g_pose_left = 0;
	g_banner_now = false, g_banner_arg = -1, g_banner_tries = 0;
	logf("secret ai: her lose sequence is over (stage %d, battle phase %d now)", g_lose, phase());
	g_lose = 0, g_lose_t = 0, g_lose_wait = 0, g_lose_seen = false;
	g_cam_wait = false;
}
uint32_t camera_frames(int cam);
// S8.7 (2026-12-12; author: her lose pose "will sometimes get cut short"; log: the game left phase 8 by itself at
// exactly 2531 / 2531 / 2532 ms with one of the player's win poses and at 1500 ms with another, her 333 still
// playing). The phase-8 handler exe+0x6E0A70 leaves on ANY of (1) either fighter's +0xC40 bit 1 (cleared by lose_tick),
// (2) 0x6FD700(camera object [exe+0x34DC4F0 +0x238]) -> 0x6E6270: its animation [+0x168] has length +0x160 > 0 and
// length - 1 < time +0x154 (a camera animation at its end - the player's own win-pose camera, started by their win pose
// on phase 8's first frame, before lose_tick swaps the move), (3) 0x6EC7D0(f1, f2) = the skip (a +0xE10 press; it also
// sets byte [0x248780() +0x2A2]). While her lose pose plays (g_lose == 1) (2) and (3) answer "no" too; what they would
// have answered is logged. From the handover on the game's own exits run as ever (the player's win pose ends the part).
// S8.7 test 1 (author 2026-12-12: with the win pose picked by a held button "the sequence got cut short as before";
// log: that pose's camera animation is 150 frames, ended at her frame 150 and STAYED ended - the part was left 2
// frames after the handover, before the restarted win pose had begun its own camera animation; the other pose's 190
// frame animation is taken away at her frame 176, so nothing stale was left). So the answer stays "no" after the
// handover too, until the camera's animation is a new one (another object, or its time gone back) - at most 30 frames.
using CamEndFn = bool(__fastcall *)(uintptr_t);
using SkipFn = bool(__fastcall *)(uintptr_t, uintptr_t);
CamEndFn g_camend_orig = nullptr;
SkipFn g_skip_orig = nullptr;
int g_lose_held[2] = {};
float g_lose_camlen = -1.0f;
uint64_t g_cam_old = 0;
float g_cam_old_at = 0;
bool cam_anim(uintptr_t cam, uint64_t &an, float &len, float &at)
{
	an = 0, len = 0, at = 0;
	if (!cam || !t7::rd(cam + 0x168, an) || !an)
		return false;
	return t7::rd(uintptr_t(an) + 0x160, len) && t7::rd(uintptr_t(an) + 0x154, at);
}
// (Build 1b read the camera object through exe+0x34DC4F0 +0x238 here and got "none" while the hook's own object held
// the ended animation - so the ended one passed for new and the part was left at once, author's test 2. Now the last
// state the hook itself saw during her pose is the "old" one.)
float g_cam_old_len = 0;
void cam_handover()
{
	g_cam_wait = true;
	logf("secret ai: at the handover the game's camera animation is %s (length %.0f, at %.0f) - its end does not count for the win pose",
		g_cam_old ? (g_cam_old_len > 0 && g_cam_old_len - 1.0f < g_cam_old_at ? "at its END" : "still running") : "none", g_cam_old_len, g_cam_old_at);
}
bool __fastcall camend_hook(uintptr_t cam)
{
	const bool r = g_camend_orig(cam);
	if (const int own = ::skins::scene_exit(r); own >= 0) // v2.0 W7 (skins.hpp, included earlier): the part lasts as long as a skin's own win pose (-1 = none, 0 = hold, 1 = end)
		return own == 1;
	if (g_lose == 2 && g_cam_wait)
	{
		uint64_t an = 0;
		float len = 0, at = 0;
		cam_anim(cam, an, len, at);
		// (Build 1c, author's test 3: the 190-frame pose's old animation had been emptied - same object, length 0 - so
		// "another object or time gone back" never came true, the camera's end was never counted and the part only ended
		// through the move-over fallback, 20 frames after the pose: "Leo reverted to the idle pose abruptly")
		if (an && len > 0 && (an != g_cam_old || len != g_cam_old_len || at < g_cam_old_at))
		{
			g_cam_wait = false;
			logf("secret ai: the player's win pose frame %d - its own camera animation runs (length %.0f, at %.0f)%s", g_pose_n, len, at,
				r ? " - the game says ENDED" : "");
			return r;
		}
		// none yet: the old one's end never counts (without a camera of its own the pose ends the part when its move is
		// over - lose_tick's scene-done fallback)
		static int said = 0;
		if (g_pose_n == 30 && said != g_pose_n)
			logf("secret ai: the player's win pose frame 30 - still no camera animation of its own (the old one: length %.0f, at %.0f)", len, at);
		said = g_pose_n;
		return false;
	}
	if (g_lose != 1)
		return r;
	uint64_t an = 0;
	float len = 0, at = 0;
	int t = 0;
	cam_anim(cam, an, len, at);
	g_cam_old = an, g_cam_old_len = len, g_cam_old_at = at;
	t7::rd(me() + 0x1D4, t);
	if (len != g_lose_camlen)
		g_lose_camlen = len, logf("secret ai: her lose pose frame %d - the game's camera animation: length %.0f, at %.0f", t, len, at);
	if (r && !g_lose_held[0]++)
		logf("secret ai: her lose pose frame %d - the game's camera animation ended (length %.0f, at %.0f): the part is NOT left (held until her pose is over)",
			t, len, at);
	return false;
}
bool __fastcall skip_hook(uintptr_t f1, uintptr_t f2)
{
	if (g_lose != 1)
		return g_skip_orig(f1, f2);
	const uintptr_t blk = reinterpret_cast<uintptr_t(__fastcall *)()>(t7::exe_base() + 0x248780)();
	uint8_t was = 0;
	const bool have = blk && t7::rd(blk + 0x2A2, was);
	const bool r = g_skip_orig(f1, f2);
	if (r)
	{
		if (have)
			*reinterpret_cast<volatile uint8_t *>(blk + 0x2A2) = was;
		int t = 0;
		t7::rd(me() + 0x1D4, t);
		if (!g_lose_held[1]++)
			logf("secret ai: her lose pose frame %d - a skip press: the part is NOT left (held until her pose is over)", t);
	}
	return false;
}
void lose_install()
{
	static const uint8_t pc[] = { 0x48, 0x83, 0xB9, 0x68, 0x01, 0x00, 0x00, 0x00 }; // cmp qword [rcx+0x168], 0
	static const uint8_t ps[] = { 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18 };
	auto *fc = reinterpret_cast<void *>(t7::exe_base() + 0x6FD700), *fs = reinterpret_cast<void *>(t7::exe_base() + 0x6EC7D0);
	const bool okc = coex::cmp(fc, pc, sizeof pc) == 0 && MH_CreateHook(fc, reinterpret_cast<void *>(&camend_hook), reinterpret_cast<void **>(&g_camend_orig)) == MH_OK &&
		MH_EnableHook(fc) == MH_OK;
	const bool oks = coex::cmp(fs, ps, sizeof ps) == 0 && MH_CreateHook(fs, reinterpret_cast<void *>(&skip_hook), reinterpret_cast<void **>(&g_skip_orig)) == MH_OK &&
		MH_EnableHook(fs) == MH_OK;
	if (!okc || !oks)
		logf("secret: lose pose hooks failed (camera end %s, skip %s) - her lose pose can be cut short", okc ? "ok" : "FAILED", oks ? "ok" : "FAILED");
}
// (Build 2b recon: fighter snapshots found the loser-hide fields +0x8 / +0x120C; the trace found YouWin_mc - both removed)
// once a frame in phase 8 when the player has won the match
void lose_tick(int id)
{
	if (g_lose == 0)
	{
		g_lose = 1, g_lose_t = 0, g_lose_wait = 0, g_lose_seen = false;
		g_lose_held[0] = g_lose_held[1] = 0, g_lose_camlen = -1.0f, g_banner_tries = 0, g_bits_seen = 0, g_cam_wait = false, g_cam_old = 0, g_cam_old_len = 0, g_cam_old_at = 0;
		const bool ok = force(kLosePose), pi = player_idle();
		logf("secret ai: the player won the match - her lose pose (move %d) %s; the player's win pose %s", kLosePose, ok ? "starts" : "could not be set",
			pi ? "waits (their idle meanwhile)" : "NOT replaced (no idle found)");
	}
	if (g_lose == 1)
	{
		swap_shown(true);
		scene_bits_clear(), player_idle();
		if (part_frame() > kPartHold)
			part_frame() = kPartHold;
		int t = 0;
		const bool on = id == kLosePose;
		if (on)
			g_lose_seen = true, t7::rd(me() + 0x1D4, t);
		if ((on && t >= kLoseLen - 1) || (!on && g_lose_seen) || (!on && ++g_lose_wait >= 30))
		{
			// author 2026-12-07: no 209 - after her lose pose the player's own win pose, voice and all, as the game does it
			g_lose = 2, g_pose_n = 0, g_pose_left = 0;
			swap_shown(false);
			*reinterpret_cast<volatile uint8_t *>(me() + 0x8) = 0, *reinterpret_cast<volatile float *>(me() + 0x120C) = 0.0f; // hidden again, as the game had her
			cam_handover();
			const bool had = g_banner_arg.load() >= 0;
			banner_show(); // (only if one was held after all; it also brings the result movie back, summary part hidden)
			const uint32_t yw = wsnd::post_held();
			player_voices(false);
			logf("secret ai: the win-pose part's frame counter %d -> 0 - the game's own YOU WIN moment comes at its frame 30 (held by us: banner %s, announcer %s)",
				part_frame(), had ? "YES - replayed" : "none", yw ? "YES - replayed" : "none");
			part_frame() = 0;
			if (g_player_pose)
				*reinterpret_cast<volatile int *>(opp() + 0x1D4) = 99999, *reinterpret_cast<volatile uint64_t *>(opp() + 0xDA0) = g_player_pose;
			logf("secret ai: her lose pose ended (frame %d%s) - the player's win pose (move %d) %s", t, on ? "" : ", the game left it", g_player_pose_id,
				g_player_pose ? "starts" : "is unknown - their idle stays");
		}
		return;
	}
	if (g_lose == 2)
	{
		// the game ends phase 8 when the player's win-pose scene ends (their +0xC40 bit); fallback: 20 frames after the
		// move is left (or 12 s), the bit is set the way the scene would
		uint64_t cur = 0;
		t7::rd(opp() + 0x218, cur);
		if (g_banner_arg.load() >= 0)
			banner_show(); // S8.7: the HUD refused it at the handover - again until it is taken
		++g_pose_n;
		if (g_player_pose && cur != g_player_pose && ::skins::scene_exit(false) < 0) // a skin's own win pose plays a copy of the move (skins.hpp own scenes): not "left"
			++g_pose_left;
		if ((g_pose_left == 20 || g_pose_n == 720) && !(*reinterpret_cast<volatile uint32_t *>(opp() + 0xC40) & 1))
		{
			*reinterpret_cast<volatile uint32_t *>(opp() + 0xC40) |= 1;
			logf("secret ai: the player's win pose did not end the part by itself (%d frames) - scene-done flag set", g_pose_n);
		}
	}
}

// pre-fight (intro / round call) and the round's end. True = handled (her AI does not run this frame).
bool edges(int id)
{
	Edge &e = g_edge;
	const int ph = phase();
	const ULONGLONG now = GetTickCount64();
	if (ph != e.last_phase)
	{
		logf("secret ai: battle phase %d -> %d after %llu ms (round %d, her move %d)", e.last_phase, ph, e.last_phase < 0 ? 0ull : now - e.phase_t,
			t7::read_global(warmup::kRound), id);
		if (e.last_phase == 5 && e.end)
			logf("secret ai: the K.O. part lasted %llu ms", now - e.end_t);
		e.last_phase = ph, e.phase_t = now;
	}
	if (ph != 8 && g_lose)
		lose_reset();
	if (ph == 4 || ph == 21 || ph == 1 || ph == 36 || ph == 38)
		player_voices(false); // a next round / the match's end: the voices are back
	if (ph == 4 || ph == 21) // the fight is on (21 = Practice)
	{
		if (!e.fought || e.end)
		{
			const bool again = e.end != 0;
			const ULONGLONG pt = e.phase_t;
			e = Edge{};
			e.fought = true, e.last_phase = ph, e.phase_t = pt, e.intro = 2;
			g_brk = 0, bsnd::g_cut = false;
			rules::round_reset(); // hands back, laser unused, a new switch value (each round, as the original)
			set_idle(kFight);
			force(kFight);
			if (again)
				logf("secret ai: the fight is on again - she starts whole");
			if (g_who == 2)
				music_on("the fight is on");
		}
		return false;
	}
	set_idle(kStand);
	if (!e.fought) // before the fight: round 1's intro, else she stands
	{
		const int round = t7::read_global(warmup::kRound);
		if (ph == 1 && round <= 1 && e.intro == 0)
		{
			e.intro = force(kIntro) ? 1 : 2;
			logf("secret ai: her intro (move %d) %s", kIntro, e.intro == 1 ? "starts" : "could not be set");
			if (g_who == 2)
				music_on("her intro");
		}
		else if (e.intro == 1 && id == kIntro)
		{
			t7::rd(me() + 0x1D4, e.intro_t);
			if (ph == 1 && e.intro_t >= kIntroLen - 3)
				scene_done();
		}
		else if (e.intro == 1 && e.intro_t == 0 && ++e.intro_after < 30)
			; // (the forced move shows from the next tick on)
		else if (e.intro == 1 && ph == 1 && e.intro_t > 0 && e.intro_t < 120 && e.intro_restarts < 1)
		{
			// the game took her out of her intro early (its own turn for her intro): ours again, once
			logf("secret ai: the game set her move %d at frame %d of her intro - her intro starts again", id, e.intro_t);
			++e.intro_restarts, e.intro_t = 0, e.intro_after = 0;
			force(kIntro);
		}
		else if (e.intro == 1)
			e.intro = 2, e.intro_after = 0, logf("secret ai: her intro ended (frame %d) - she stands in her stance (move %d)", e.intro_t, id);
		if (ph == 1 && side() == 0 && e.intro >= 1) // Build 3c: she is P1 - the player stands (their intro is P2's)
			player_stand();
		// Build 3e (author's test of 3c: her intro cameras ran but "[her] model did not appear onscreen, only Leo in idle
		// stance"): the game hides the fighter whose intro does not play (P1 = her, byte +0x8 / float +0x120C, as it hides
		// the loser in phase 8) - swapped for her intro, as in her lose sequence; the player is shown again after it
		if (side() == 0 && ph == 1 && e.intro == 1)
			swap_shown(true);
		else if (side() == 0)
			swap_shown(false);
		if (ph == 1 && e.intro == 2)
		{
			scene_end(++e.scene_n, "intro");
			if (side() == 0 && scene_bit()) // the game's intro part waits for P2's (the player's) scene: over with hers
				*reinterpret_cast<volatile uint32_t *>(opp() + 0xC40) |= 1;
		}
		// fallback: if the game has not left the intro 1.5 s after hers, it ends the way Start ends it (the round call)
		if (ph == 1 && e.intro == 2 && ++e.intro_after >= 90)
		{
			e.intro = 3;
			if (gb::g_phase_orig)
				gb::g_phase_orig(3), logf("secret ai: the intro phase did not end by itself - on to the round call (battle phase %d now)", phase());
		}
		const bool in_intro = id == kIntro || id == kIntroEnd;
		if (!in_intro && id != kStand && ph != 1)
			force(kStand);
		if (ph == 3 && g_who == 2)
			music_on("the round call");
		g_ai_last = id;
		return true;
	}
	// the round is over
	const uintptr_t p = me(), o = opp();
	const int wins[2] = { t7::read_global(warmup::kWins1), t7::read_global(warmup::kWins2) };
	const int hs = side() > 0 ? 1 : 0;
	if (!e.end)
	{
		const int32_t hp = health_get(p), ohp = health_get(o);
		e.end = hp <= 0 ? 2 : 1;
		e.end_t = now, e.ko = 0, e.pose = false;
		logf("secret ai: round over (phase %d, wins her %d / the player %d): her health %.1f, the player's %.1f -> %s", ph, wins[hs], wins[hs ^ 1],
			hp / 65536.0, ohp / 65536.0, e.end == 2 ? "her K.O. animation" : "she stands");
	}
	// only in the K.O. part (phase 5): 36 / 38 (the match's end) clear it above - holding it there too toggled it every
	// frame and could leave it on into later normal matches (author's test 2026-12-07: their win voice / You Win gone)
	if (ph == 5 && wins[hs ^ 1] >= 1 && wins[hs ^ 1] >= wins[hs])
		player_voices(true); // the round is over and the player may have won the match: their win pose must start silent
	else if (ph == 8 && wins[hs] > wins[hs ^ 1])
		player_voices(false); // she won the match
	if (ph == 8 && wins[hs ^ 1] > wins[hs]) // the player won the match: her lose pose instead of their win pose
	{
		lose_tick(id);
		g_ai_last = id;
		return true;
	}
	int want = kStand;
	if (e.end == 2)
	{
		const int ko = kKoMove;
		// with her own slow motion on, 210's length comes from its speed events (about 3.2 s, longer than the K.O. part:
		// it starts at once and its last, nearly normal-speed frames are cut); else the measured length
		int ko_ms = g_ko_ms;
		if (rules::hers_now() && size_t(ko) < rules::g_ev.size())
		{
			const int len = g_ko_ms * 60 / 1000; // its move frames (76)
			double ticks = 0;
			int f = 1, v = 4096;
			for (const auto &ev : rules::g_ev[ko])
				if (ev.prop == 0x80BA && ev.frame <= len && ev.value > 0)
					ticks += (ev.frame - f) * 4096.0 / v, f = ev.frame, v = ev.value;
			ko_ms = int((ticks + (len - f) * 4096.0 / v) * 1000 / 60);
		}
		const int delay = std::max(0, kKoPartMs - ko_ms - 50); // 210 ends with the K.O. part
		if (e.ko == 0 && now - e.end_t >= ULONGLONG(delay))
			e.ko = force(ko) ? 1 : 2, e.ko_t = now,
			logf("secret ai: her K.O. animation (move %d) starts %llu ms after the K.O. (delay %d ms)", ko, now - e.end_t, delay);
		else if (e.ko == 1 && id != ko && g_ai_last == ko)
		{
			e.ko = 2;
			const int ran = int(now - e.ko_t);
			logf("secret ai: her K.O. animation ran %d ms (phase %d now, %llu ms after the K.O.)", ran, ph, now - e.end_t);
			if (ran > 500 && ran < 6000 && !rules::hers_now())
				g_ko_ms = ran; // the next round's timing uses it (only measured at normal speed)
		}
		if (e.ko == 1 || (e.ko == 0))
			want = e.ko == 1 ? ko : kStand;
		else
			want = id; // after it: as the game leaves her (the cut follows)
	}
	else if (ph == 8 && wins[hs] > wins[hs ^ 1]) // she won the match: her win pose in the win-pose part
	{
		if (!e.pose)
		{
			const bool ok = force(kWinPose);
			e.pose = true;
			logf("secret ai: her win pose (move %d) %s", kWinPose, ok ? "starts" : "could not be set");
			want = id;
		}
		else if (id == kWinPose)
		{
			e.pose_seen = true, want = id;
			int t = 0;
			if (t7::rd(me() + 0x1D4, t) && t >= kWinLen - 3)
				scene_done();
		}
		else if (!e.pose_seen && ++e.pose_wait < 30)
			want = id; // the forced move shows from the next tick on
		else
		{
			want = kStand;
			scene_end(++e.scene_n, "win pose"); // the game moves on to the match end when the flag is set
			// (no phase-call fallback: the phase function cannot end the match - phase 36 is set elsewhere; Start skips)
			if (++e.pose_after == 90 && !e.pose_done)
				e.pose_done = true, logf("secret ai: the win-pose part goes on 1.5 s after her win pose (Start skips it)");
		}
	}
	if (id != want && want == kStand && e.ko != 1)
		force(kStand);
	g_ai_last = id;
	return true;
}

// S8.4 (2026-12-12): a turn move (128-132) left early through a link was committed in ai_tick = one frame after the
// game had already built her first frame of the next move with the old facing (capture: her body 180 deg off for that
// frame, the front legs swinging 4.3 m). turn_pre() runs in the bone builder's pre-hook (mats_pre, her side) - after the
// game switched the move, before it builds that frame - and commits there; ai_tick then only logs / gates / holds.
namespace turnst {
bool turned = false;
int16_t rel0 = 0, rel_prev = 0;
bool pre_done = false;  // committed by turn_pre for the current switch
uint16_t pre_d = 0;
}
void turn_apply(uintptr_t p, uint16_t d, bool yaw_too)
{
	const auto conv = reinterpret_cast<float (*)(uint16_t)>(t7::exe_base() + 0x7236C0);
	const auto norm = reinterpret_cast<float (*)(float)>(t7::exe_base() + 0x7227E0);
	const float yaw = norm(*reinterpret_cast<float *>(p + 0x100) + conv(d));
	*reinterpret_cast<volatile uint16_t *>(p + 0x1BE) += d;
	*reinterpret_cast<volatile uint16_t *>(p + 0x1C0) += d;
	*reinterpret_cast<volatile uint16_t *>(p + 0xEE) += d;
	*reinterpret_cast<volatile float *>(p + 0x100) = yaw;
	if (yaw_too)
		*reinterpret_cast<volatile float *>(p + 0x1B8) = yaw;
}
void turn_pre()
{
	if (!g_ai || turnst::pre_done || turnst::turned || !ours())
		return;
	const int id = cur_id();
	if (id == g_ai_last || g_ai_last < 128 || g_ai_last > 132)
		return;
	turnst::pre_d = uint16_t(turnst::rel_prev - turnst::rel0);
	turn_apply(me(), turnst::pre_d, true);
	turnst::pre_done = true;
}
void ai_tick()
{
	if (!g_ai)
		return;
	if (!ours())
		return;
	const uintptr_t p = me(), p1 = opp();
	auto w = [p](uint32_t off, int32_t v) { *reinterpret_cast<volatile int32_t *>(p + off) = v; };
	static const int th[3] = { 85, 65, 45 }, brk[3] = { 207, 205, 208 };
	const int id = cur_id();
	int pct = 100;
	t7::rd(p + 0x1508, pct); // percent of HER bar (the game: current * 100 / max, our scaled max) - 85 / 65 / 45 stay relative
	++g_ai_frames;
	if (edges(id))
		return;
	if (g_brk < 3 && id == brk[g_brk])
	{
		++g_brk;
		logf("secret ai: armour break %d plays (move %d) - phase %d, stance %d from now", g_brk, id, g_brk + 1, 114 + g_brk);
	}
	const bool pending = g_brk < 3 && pct <= th[g_brk];
	w(0x90C, pending ? g_brk + 1 : 0);                      // the phase value her break rows test
	w(0x910, g_brk < 2), w(0x914, g_brk < 3), w(0x918, 1); // arms attached: left until break 2, right until break 3 (OUR guess)
	if (--g_pat_t <= 0)
	{
		const int r = rand() % 8;
		g_pat_t = 120, g_pattern = r < 4 ? 0 : r - 3; // 0 half of the time, else 1-4 (OUR guess; 0 = she may walk)
	}
	w(0x92C, g_pattern);
	set_idle(114 + g_brk);
	const int32_t hp1 = health_get(p1);
	if (g_ai_opp_hp >= 0 && hp1 < g_ai_opp_hp)
		logf("secret ai: the player hit, -%.1f by her move %d (frame %d)", (g_ai_opp_hp - hp1) / 65536.0, id, g_ai_frames);
	g_ai_opp_hp = hp1;
	// Turn commit (history in the project log 2026-12-06): her turn moves 128-132 turn the body in the animation only. The fighter's
	// facing is word +0x1BE (copy +0x1C0), word +0xEE and float +0x100 (what property 0x8202 "Rotate Player" adds to);
	// float +0x1B8 is the current yaw (facing + animation) from which 0x6EBFE0 makes the angle +0x1C2 and side +0x740.
	// facing += the rotation the animation showed (angle now - angle at the move's start):
	//  - in the move's LAST frame (71) when it runs to its end: the next tick shows the stance with the new facing, no pop;
	//  - else in the first tick after the move (left early through a link): one frame late.
	// Around the end her turn rows are gated (+0x928 = 1, see patch_reqs): the stance otherwise picks a second turn from
	// the values of the tick in between.
	bool &turned = turnst::turned;
	int16_t &rel0 = turnst::rel0, &rel_prev = turnst::rel_prev;
	static int gate = 0, hold_n = 0;
	static bool hold = false, fix = false;
	static int16_t hold_rel = 0;
	int tfr = 0;
	int16_t rel = 0;
	t7::rd(p + 0x1D4, tfr), t7::rd(p + 0x1C2, rel);
	const auto conv = reinterpret_cast<float (*)(uint16_t)>(t7::exe_base() + 0x7236C0);
	const auto norm = reinterpret_cast<float (*)(float)>(t7::exe_base() + 0x7227E0);
	(void)conv, (void)norm;
	auto turn_by = [&](uint16_t d, bool yaw_too) { turn_apply(p, d, yaw_too); };
	const bool in_turn = id >= 128 && id <= 132, was_turn = g_ai_last >= 128 && g_ai_last <= 132;
	const bool early = in_turn && id == g_ai_last && !turned && tfr >= 71;
	const bool late = id != g_ai_last && was_turn && !turned;
	if (early || late)
	{
		const int16_t shown = early ? rel : rel_prev;
		const uint16_t d = uint16_t(shown - rel0);
		const bool pre = late && turnst::pre_done; // S8.4: already committed before the frame's build
		if (!pre)
			turn_by(d, late);
		logf("secret ai: turn move %d %s (frame %d): angle %04X at its start, %04X shown -> facing turned by %04X", early ? id : g_ai_last,
			early ? "commits in its last frame" : pre ? "left early, committed at the switch (before the build)" : "left early, commits now", tfr,
			uint16_t(rel0), uint16_t(shown), pre ? turnst::pre_d : d);
		gate = 3;
		if (late)
			rel = shown;
		hold = (early ? id : g_ai_last) >= 131, hold_rel = shown, fix = early;
	}
	// after a last-frame commit the next tick's angle comes up short (where that goes is not known): the first tick of the
	// next move puts it back. After the backhand (131 / 132) the held angle eases to 0 by 0x200 a tick in her stance = she
	// re-aims at the player smoothly (author: "very happy" with the result).
	else if ((fix && id != g_ai_last) || (hold && id >= 113 && id <= 117))
	{
		if (fix && id != g_ai_last)
			hold_n = 0;
		fix = false;
		if (id < 113 || id > 117)
			hold = false;
		else if (hold)
			hold_rel = hold_rel > 0x200 ? int16_t(hold_rel - 0x200) : hold_rel < -0x200 ? int16_t(hold_rel + 0x200) : int16_t(0);
		const uint16_t d = uint16_t(hold_rel - rel);
		turn_by(d, true);
		if (d != 0 && ++hold_n <= 6)
			logf("secret ai: after the turn, %04X put back (angle %04X held)", uint16_t(-int16_t(d)), uint16_t(hold_rel));
		rel = hold_rel;
	}
	else if (id != g_ai_last)
		hold = false;
	// the jump stomp (156) turns her in its own animation: committed like a turn in its last frame (328) when it is more
	// than ~22 degrees (author: one turn after the jump, "great")
	{
		static int16_t a_prev = 0;
		static bool jdone = false;
		int16_t base_rel = 0;
		t7::rd(p + 0x1C6, base_rel);
		const int16_t a = int16_t(rel - base_rel);
		const bool jearly = id == 156 && id == g_ai_last && !jdone && tfr >= 328;
		if (jearly)
			a_prev = a;
		if (id != g_ai_last && g_ai_last == 156 && jdone)
			jdone = false;
		else if (jearly || (id != g_ai_last && g_ai_last == 156))
		{
			jdone = jearly;
			const bool big = a_prev > 0x1000 || a_prev < -0x1000;
			logf("secret ai: the jump stomp ended showing a rotation of %04X (angle to the player now %04X)%s", uint16_t(a_prev), uint16_t(rel),
				big ? " - committed" : "");
			if (big)
			{
				const uint16_t d = uint16_t(a_prev);
				turn_by(d, !jearly);
				if (!jearly)
					rel = int16_t(rel + int16_t(d));
				gate = 3;
			}
		}
		a_prev = a;
		if (id == 156 && tfr >= 300)
			gate = 3;
	}
	if (id != g_ai_last)
		turned = false, rel0 = rel, turnst::pre_done = false;
	if (early)
		turned = true;
	rel_prev = rel;
	if (in_turn && tfr >= 55)
		gate = 3;
	else if (gate > 0 && !early && !late)
		--gate;
	w(0x928, gate > 0);
	if (id != g_ai_last)
	{
#ifndef T7_PUBLIC // every move of hers: dev log only
		float dist = 0;
		int cls = -1;
		uint16_t ang = 0;
		t7::rd(p + 0x1450, dist), t7::rd(p + 0x740, cls), t7::rd(p + 0x1C2, ang);
		logf("secret ai: f%d %d -> %d (distance %.0f, position class %d, angle %04X, health %d %%, pattern %d, phase var %d)", g_ai_frames, g_ai_last, id,
			dist, cls, ang, pct, g_pattern, pending ? g_brk + 1 : 0);
		// S1.8 decision log (tools/w6b/s18_compare.py reads these): the distance her conditions 35 / 36 test (fighter
		// +0x74C + 4 x the opponent's index +0xD4), her health per mille, the phase counter, the flags
		static int changed_at = 0;
		uint32_t oi = 0;
		float cd = -1;
		if (t7::rd(p1 + 0xD4, oi) && oi < 8)
			t7::rd(p + 0x74C + 4 * oi, cd);
		logf("secret dec: %d -> %d wait %d hp %d ph %d dist %.0f side %d hands %d%d laser %d rules %s", g_ai_last, id, g_ai_frames - changed_at,
			rules::hp_permille(), g_brk + 1, cd, cls, rules::g_hand[0].load(), rules::g_hand[1].load(), rules::g_laser.load(),
			rules::g_books.count(g_set) && rules::g_books[g_set].mode == 1 ? "hers" : "old");
		changed_at = g_ai_frames;
#endif
		g_ai_last = id;
	}
}

// ---------------------------------------------------------------- the fight's music (the built-in Jukebox)
void music_on(const char *why)
{
	if (g_music)
		return;
	g_music = true;
	// 2026-12-23: the song is in machine_media.pak (or a loose file): the Jukebox asks machine_media.hpp for this path first
	const std::wstring f = g_dir + L"machine\\special.mp3";
	if (!mmedia::exists(L"special.mp3"))
		return void(logf("secret: no fight music file - the stage's music plays"));
	jb::embed_host_reader(&mmedia::jukebox_read);
	if (!jbx::g_active)
		return void(logf("secret: the built-in Jukebox is off - the stage's music plays instead of the fight's song"));
	jb::embed_host_fight_song(f.c_str());
	logf("secret: the fight's music starts (%s)", why);
}
void music_off(const char *why)
{
	if (!g_music.exchange(false))
		return;
	if (jbx::g_active)
		jb::embed_host_fight_song(nullptr);
	logf("secret: the fight's music ends (%s)", why);
}

// ---------------------------------------------------------------- the dev bench hands its copy over
void adopt(uint64_t G)
{
	g_who = 1, g_side = 1, g_set = G, g_edge = Edge{};
	prepare(G, "secret lab");
}

// (Build 2a recon hooks removed after the cameras were solved; the property log stays in gb::propexec_hook, dev)
// Build 2b: the banner hook (both builds; the name stays)
void hurt_install(); // S1b (defined with her pose code)
void timeup_install(); // time-out = her round (defined with the round timer)
void voice_install(); // S8.1: she is voiceless (defined with the time-up hooks)
void reach_install(); // S8.2 (defined with the time-up hooks)
void build2_install(); // S8.8 / S8.10 (defined before neck_apply)
void build3_install(); // S8.12 / S8.13 (defined before neck_apply)
void dev_hooks()
{
	hurt_install();
	timeup_install();
	voice_install();
	reach_install();
	lose_install();
	build2_install();
	build3_install();
	static const uint8_t pro[] = { 0x8B, 0xC1, 0x48, 0x8B, 0x0D }; // mov eax, ecx; mov rcx, [rip+...]
	auto *fn = reinterpret_cast<void *>(t7::exe_base() + 0x265660);
	const bool ok = coex::cmp(fn, pro, sizeof pro) == 0 && MH_CreateHook(fn, reinterpret_cast<void *>(&banner_hook), reinterpret_cast<void **>(&g_banner_orig)) == MH_OK &&
		MH_EnableHook(fn) == MH_OK;
	if (!ok)
		logf("secret: banner hook failed (the player's YOU WIN shows during her lose pose)");
}

// ---------------------------------------------------------------- her scene cameras, drawn by us (Build 2a)
// The game never played her bank (0x84C2 = 0x4000 + N runs on her and the player's scenes alike but is not the camera;
// the game's scene-camera trigger was not found). So while her intro / lose pose / win pose plays, the final view
// (exe+0x34DE4F0, set by 0x6E2030 = main.cpp cam_set_hook) is replaced by her camera, frame = her move frame.
// Her data (the scenes data): position mm in her frame (origin = her, y up, z = her forward),
// rotation rad Z * Y * X, the camera looks down its -Z, no mirroring; FOV code -> measured vertical FOV (16:9):
// 0.95 -> 0.6920, 1.0808 -> 0.8059, 1.287 -> 1.0023 rad. T7's world (recon 3): the same mm, y up, fighter root
// +0x1610 / +0x1618, yaw +0x1B8 (0 faces +z, -pi/2 faces -x). The view's fov is taken as horizontal degrees (65 = the
// battle camera ~ her 0.95 code's 39.6 vertical degrees at 16:9). Anchored at her position + yaw at the scene's start.
int scene_id(int id) { return (id == kIntro || (id == kLosePose && g_lose == 1) || id == kWinPose) ? id : -1; }
uint32_t camera_frames(int cam)
{
	const uint8_t *m = reinterpret_cast<const uint8_t *>(cameras());
	uint32_t count = 0, off = 0, frames = 0;
	if (!m)
		return 0;
	memcpy(&count, m + 0xC, 4);
	if (uint32_t(cam) >= count)
		return 0;
	memcpy(&off, m + 0x14 + 4 * cam, 4), memcpy(&frames, m + off + 4, 4);
	return frames;
}
struct SceneCam
{
	int id = -1;
	float px = 0, pz = 0, yaw = 0;
	int t0 = 0;    // her move frame when the anchor was first read
	float turn = 0, fovk = 1.0f; // dev tuning (machine\cam_dev.txt: intro turn, win turn, lose turn (degrees), mirror 0/1, fov factor)
	bool mirror = false;
};
SceneCam g_sc;
// S8.3 (author 2026-12-12: her scene cameras "focus on her left arm rather than her head"): the game draws her scenes
// at the STAGE ORIGIN (pose capture fit: intro (-7, 8) facing 3.140, win pose (12, -23) facing 0.010) while +0x1610 /
// 18 still hold her fight position (1.95 m off) and the intro's +0x1C2 re-read had turned 38 deg. Her root bone slot
// 0 as drawn (her bone buffer, the matrices the screen uses; translation floats 28 / 30, forward axis row floats 24 /
// 26 = (sin, cos) of the facing) gives where she really stands; the original's root stays at its scene origin (within
// 0.03 m on the first frames, yaw 0). Read on the scene's frames 1-5, then locked = the camera's own motion unchanged.
bool drawn_anchor(float &x, float &z, float &yaw)
{
	if (g_side < 0 || g_side > 1 || !warmup::g_main_mats[g_side])
		return false;
	float m[40];
	if (!t7::safe_copy(m, warmup::g_main_mats[g_side], sizeof m))
		return false;
	for (int i = 16; i < 31; ++i)
		if (!std::isfinite(m[i]))
			return false;
	const float fl = std::hypot(m[24], m[26]);
	if (fl < 0.5f || std::fabs(m[28]) > 100000 || std::fabs(m[30]) > 100000)
		return false;
	x = m[28], z = m[30], yaw = std::atan2(m[24], m[26]);
	return true;
}
// fighter-field anchor (before S8.3; the fallback)
void field_anchor(int cam, float &x, float &z, float &yaw)
{
	t7::rd(me() + 0x1610, x), t7::rd(me() + 0x1618, z);
	if (cam == 0)
	{
		int16_t shown = 0;
		t7::rd(me() + 0x1C2, shown), yaw = float(shown) * 3.14159265f / 32768.0f;
	}
	else
		t7::rd(me() + 0x1B8, yaw);
}
void scene_anchor(int cam, int t)
{
	float fx = 0, fz = 0, fy = 0;
	field_anchor(cam, fx, fz, fy);
	g_sc.px = fx, g_sc.pz = fz, g_sc.yaw = fy;
	float dx = 0, dz = 0, dy = 0;
	const bool drawn = drawn_anchor(dx, dz, dy);
	if (drawn)
		g_sc.px = dx, g_sc.pz = dz, g_sc.yaw = dy;
	static bool warned = false;
	if (!drawn && !warned)
		warned = true, logf("secret cam: her drawn body unreadable - scene camera on her fight position");
	(void)cam, (void)t;
}
float vfov_of(float code)
{
	static const float c[3] = { 0.95f, 1.0808f, 1.287f }, r[3] = { 0.6920f, 0.8059f, 1.0023f };
	if (code <= c[0])
		return r[0] * code / c[0];
	for (int i = 0; i < 2; ++i)
		if (code <= c[i + 1])
			return r[i] + (r[i + 1] - r[i]) * (code - c[i]) / (c[i + 1] - c[i]);
	return r[2] * code / c[2];
}
bool scene_view(float *v)
{
	if (!g_set || !ours())
		return false;
	const int id = scene_id(cur_id());
	const int cam = id == kIntro ? 0 : id == kLosePose ? 1 : id == kWinPose ? 2 : id == kAfterLose ? 3 : -1;
	if (cam < 0)
		return g_sc.id = -1, false;
	const uint64_t bank = cameras();
	if (!bank)
		return false;
	const uint8_t *m = reinterpret_cast<const uint8_t *>(bank);
	uint32_t count = 0, off = 0, frames = 0;
	memcpy(&count, m + 0xC, 4);
	if (uint32_t(cam) >= count)
		return false;
	memcpy(&off, m + 0x14 + 4 * cam, 4), memcpy(&frames, m + off + 4, 4);
	if (!frames)
		return false;
	int t = 1;
	if (cam == 3)
		t = g_lose_t;
	else
		t7::rd(me() + 0x1D4, t);
	if (g_sc.id != id)
	{
		g_sc = SceneCam{};
		g_sc.id = id;
		// facing = the angle the game SHOWS (+0x1C2, 0x10000 = a turn): in her win pose +0x1B8 / +0x1BE / +0x100 read 0
		// while +0x1C2 = 0x7CEA (~175 degrees); in her intro all agree (0x7FF3 = 3.140 rad)
		// her end-of-match scenes (phase 8): the game resets BOTH fighters' facing to 0 there (+0x1B8 / +0x1BE / +0xEE /
		// +0x100 all 0) while +0x1C2 keeps the fight's last angle. Since S8.3: her drawn body (field_anchor = fallback).
		g_sc.t0 = t;
		scene_anchor(cam, t);
	}
	// author's test 2026-12-06: the 2nd encounter's intro was anchored ~30 m off - on the intro's first frame her
	// position still held the previous fight's (the other fighter's place there). It settles within a frame or two:
	// position re-read during the scene's first 5 frames (the facing too, by the same rule as above)
	if (t <= 5 && t > g_sc.t0)
	{
		g_sc.t0 = t;
		scene_anchor(cam, t);
	}
	const int k = std::clamp(t - 1, 0, int(frames) - 1);
	float f[12];
	memcpy(f, m + off + 0x18 + 48 * size_t(k), sizeof f);
	// camera axes in her frame: R = Rz(c) Ry(b) Rx(a); forward = -column 2, up = column 1
	const float ca = cosf(f[3]), sa = sinf(f[3]), cb = cosf(f[4]), sb = sinf(f[4]), cc = cosf(f[5]), sc = sinf(f[5]);
	const float up[3] = { cc * sb * sa - sc * ca, sc * sb * sa + cc * ca, cb * sa };
	const float fw[3] = { -(cc * sb * ca + sc * sa), -(sc * sb * ca - cc * sa), -(cb * ca) };
	const float mx = g_sc.mirror ? -1.0f : 1.0f, yaw = g_sc.yaw + g_sc.turn * 3.14159265f / 180.0f, cy = cosf(yaw), sy = sinf(yaw);
	auto rot = [&](float x, float z, float &ox, float &oz) { x *= mx, ox = x * cy + z * sy, oz = -x * sy + z * cy; };
	float ex, ez, fx, fz, ux, uz;
	rot(f[0], f[2], ex, ez), rot(fw[0], fw[2], fx, fz), rot(up[0], up[2], ux, uz);
	v[0] = g_sc.px + ex, v[1] = f[1], v[2] = g_sc.pz + ez;
	v[4] = v[0] + fx * 1000.0f, v[5] = v[1] + fw[1] * 1000.0f, v[6] = v[2] + fz * 1000.0f;
	v[8] = ux, v[9] = up[1], v[10] = uz;
	const float vf = vfov_of(f[6]);
	v[12] = 2.0f * atanf(tanf(vf * 0.5f) * 16.0f / 9.0f) * 180.0f / 3.14159265f * g_sc.fovk;
	return true;
}

// Win pose (author 2026-12-06): her camera sat in exe+0x34DE4F0 every frame, yet the screen showed the game's own
// shot unchanged - in phase 8 the picture comes from another view. Probe: every view the setter 0x6E2030 writes during
// her win pose is logged (dev) and gets her camera too (win pose only - the intro is right as it is).
bool scene_view_any(uintptr_t dst, float *v)
{
	// (her lose pose 333 / 209 play in phase 8 as well)
	if (!ours() || g_sc.id == kIntro || g_sc.id < 0 || scene_id(cur_id()) != g_sc.id)
		return false;
	float keep[14];
	memcpy(keep, v, sizeof keep);
	if (!scene_view(v))
		return memcpy(v, keep, sizeof keep), false;
	return true;
}

// ---------------------------------------------------------------- 99-second rounds (author 2026-12-06: "very necessary")
// The boss fight's rounds last 99 s whatever the player's Round Time option says. The round timer = battle block
// +0x8, frames left (brain.hpp Timer Awareness: 3600 at "Fight!" for 60 s). It is set to 99 s during each round call; in
// the fight it follows the game's own countdown (each frame the game took off is taken off ours, so a pause stops it).
// If the game does not count at all for 2 s (the "infinite" option), we count once a frame ourselves. The block is
// logged at the call, at Fight! and 2 s in (first test: what the option changes).
constexpr int kRoundFrames = 99 * 60;
int round_frames()
{
	return kRoundFrames;
}
void timer_tick()
{
	static int left = -1, last_ph = -1, n4 = 0, zero_n = 0, still = 0;
	static bool self = false;
	const int ph = phase();
	volatile int32_t *t = reinterpret_cast<volatile int32_t *>(t7::exe_base() + 0x34CD4E0 + 0x8);
	auto dump = [](const char *when) {
		int32_t v[12];
		for (int i = 0; i < 12; ++i)
			v[i] = t7::read_global(0x34CD4E0 + 4 * i);
		logf("secret: round timer %s - battle block %X %X %X %X %X %X %X %X %X %X %X %X", when, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9],
			v[10], v[11]);
	};
	if (ph == 3)
	{
		if (last_ph != 3)
			dump("at the round call (as the game set it)");
		*t = round_frames(), left = round_frames(), n4 = 0, zero_n = 0, still = 0, self = false;
	}
	else if (ph == 4 && left >= 0)
	{
		if (n4 == 0)
			dump("at Fight!");
		if (++n4 == 120)
			dump("2 s into the round");
		const int g = *t; // what the game made of our last value
		// paused (author 2026-12-07: the boss fight's timer ran on in the pause menu): the UI state is 3 while paused, 2
		// in the fight (gbmenu.hpp). Paused = nothing counts, and the pause cannot pass for the "infinite" option
		const bool paused = t7::read_global(gbm::kUiState) != 2;
		if (paused)
			still = 0;
		else if (g < left && g >= left - 8) // the game's tick(s); a bigger change = the game set its own time: ignored
			left = std::max(0, g), still = 0;
		else if (!self && ++still >= 120)
			self = true, logf("secret: the game does not count the round time down - we count it");
		if (self && !paused)
			left = std::max(0, left - 1);
		*t = left;
		if (left == 0 && ++zero_n % 120 == 1)
			logf("secret: round timer at 0 and the round goes on (%d frames) - the game's time-out did not come", zero_n);
	}
	else if (ph != 4)
		left = ph == 5 || ph == 8 ? left : -1;
	last_ph = ph;
}

// ---------------------------------------------------------------- time-out = her round (author 2026-12-11)
// "the only way to win a round against her is to beat her and reduce her health to zero"; a time-out goes to her,
// also a double K.O. at the time-out. The game decides a round's end in two functions called back to back once per
// round end (exe 0x6DEB16 / 0x6DEB21, their only callers), both reading each side's health through 0x732F00(fighter
// +0x14E0; side at +0, 16.16 health, > 0 = standing):
//   0x6E9C60 the round-end flags (exe+0x34DB82C): 1 = time-up (round time not infinite = 0x6FD760 false, battle block
//            +0x8 <= 0, both standing), 0x20 = equal health at the time-up (a draw), 0x26 = double K.O., 2 = a winner
//            (+8 Perfect = the winner's +0x1508 health percent 100, +0x10 Great < 5); the winner = the one standing,
//            else the one with more whole points ((v + 0xFFFF) >> 16, 0x732FA0)
//   0x6EB580 the round wins (battle block +0x20 / +0x110; the same comparison)
// While either runs at a time-up in her fight (offline), HER health as 0x732F00 reports it to that thread is raised to
// one whole point above the player's (standing) - nothing is written. Not touched: the player K.O.'d her (she is down,
// the player stands), any round end before the time-up (a double K.O. with time left stays the game's).
namespace tu {
using HpFn = int32_t(__fastcall *)(uintptr_t);
using EndFn = void(__fastcall *)(uintptr_t, uintptr_t);
HpFn g_hp_orig = nullptr;
EndFn g_flags_orig = nullptr, g_result_orig = nullptr;
std::atomic<DWORD> g_tid{ 0 }; // the thread inside a forced call, 0 = none
int g_her = -1;                // her side during it
int32_t g_her_v = 0;           // her health as the two functions see it
int32_t __fastcall hp_hook(uintptr_t h)
{
	if (const DWORD t = g_tid.load(std::memory_order_relaxed); t != 0 && t == GetCurrentThreadId())
	{
		int s = -1;
		if (t7::rd(h, s) && s == g_her)
			return g_her_v;
	}
	return g_hp_orig(h);
}
// her value at this round end, or false = the game's own result
bool decide(int32_t &v, int32_t &hv, int32_t &pv)
{
	const int hs = g_side.load();
	if (!g_who || !secret::g_boss_fight || hs < 0 || hs > 1 || !offline_fight())
		return false;
	if (reinterpret_cast<bool (*)()>(t7::exe_base() + 0x6FD760)() || t7::read_global(0x34CD4E0 + 0x8) > 0)
		return false; // not a time-up (the game's own test)
	hv = g_hp_orig(fighter_at(hs) + 0x14E0), pv = g_hp_orig(fighter_at(1 - hs) + 0x14E0);
	if (hv <= 0 && pv > 0)
		return false; // she went down: the player's round
	const int pi = pv > 0 ? (pv + 0xFFFF) >> 16 : 0, hi = hv > 0 ? (hv + 0xFFFF) >> 16 : 0;
	v = hi > pi ? hv : (pi + 1) << 16;
	return true;
}
void forced(EndFn orig, uintptr_t a, uintptr_t b, bool result)
{
	int32_t v = 0, hv = 0, pv = 0;
	if (!decide(v, hv, pv))
		return orig(a, b);
	const int w0 = t7::read_global(0x34CD4E0 + 0x20), w1 = t7::read_global(0x34CD4E0 + 0x110);
	g_her = g_side.load(), g_her_v = v, g_tid = GetCurrentThreadId();
	orig(a, b);
	g_tid = 0;
	if (!result)
		logf("secret time-up: her round (her health %d, the player's %d -> she counts as %d); round-end flags %X", (hv + 0xFFFF) >> 16,
			(pv + 0xFFFF) >> 16, v >> 16, t7::read_global(0x34DB82C));
	else
		logf("secret time-up: round wins P1 %d -> %d, P2 %d -> %d (she is P%d)", w0, t7::read_global(0x34CD4E0 + 0x20), w1,
			t7::read_global(0x34CD4E0 + 0x110), g_her + 1);
}
void __fastcall flags_hook(uintptr_t a, uintptr_t b) { forced(g_flags_orig, a, b, false); }
void __fastcall result_hook(uintptr_t a, uintptr_t b) { forced(g_result_orig, a, b, true); }
}
void timeup_install()
{
	struct H { uintptr_t at; const char *pro; size_t n; void *fn; void **orig; };
	const H hs[] = {
		{ 0x732F00, "\x40\x53\x48\x83\xEC\x20\x48\x8B\x51\x10", 10, reinterpret_cast<void *>(&tu::hp_hook), reinterpret_cast<void **>(&tu::g_hp_orig) },
		{ 0x6E9C60, "\x48\x89\x5C\x24\x20\x48\x89\x54\x24\x10", 10, reinterpret_cast<void *>(&tu::flags_hook), reinterpret_cast<void **>(&tu::g_flags_orig) },
		{ 0x6EB580, "\x48\x89\x5C\x24\x20\x55\x56\x57\x41\x54", 10, reinterpret_cast<void *>(&tu::result_hook), reinterpret_cast<void **>(&tu::g_result_orig) },
	};
	for (const H &h : hs)
		if (coex::cmp(reinterpret_cast<void *>(t7::exe_base() + h.at), h.pro, h.n) != 0)
			return logf("secret: time-up hooks not installed (exe+%llX differs) - time-outs follow the game's rule", (unsigned long long)h.at);
	for (const H &h : hs)
	{
		void *fn = reinterpret_cast<void *>(t7::exe_base() + h.at);
		if (MH_CreateHook(fn, h.fn, h.orig) != MH_OK || MH_EnableHook(fn) != MH_OK)
			return logf("secret: time-up hook at exe+%llX failed - time-outs follow the game's rule", (unsigned long long)h.at);
	}
}

// S8.1 (author 2026-12-11 / 12: Jack-7's voice on her attacks, turns, stomps, gatling): the game's automatic voice
// system (per frame, 0x789AB0 from 0x78C3E7: attack shouts 0x174-0x177 at an attack's start via 0x7933C0, effort /
// grunt voices 0x2B7-0x2C0 via 0x789530) and the voice-table cues (0x793510) all end in ONE function, exe 0x793620
// (fighter, voice id, face id): it posts the voice (0x735FA0 -> queue type 0x1C) and drives the face, and already skips
// the game's own voiceless character ids 0x2A / 0x4B. For HER fighter (ours(): her moveset on it, offline) it now
// returns at once = she is voiceless like those; the player and every non-voice sound are untouched. Both builds.
namespace voice {
using Fn = void (*)(uintptr_t, int, int);
Fn g_orig = nullptr;
void hook(uintptr_t f, int id, int face)
{
	if (f && f == me() && ours())
		return; // she is voiceless
	if (f && skapi::g_moku_fighter && skapi::g_moku_fighter(f))
		return; // Mokujin is voiceless in the fight too (2026-12-23; no face movement either - skins.hpp drops the rest of his)
	const skapi::VoiceOf who(f); // a special skin's own voice (skins.hpp)
	g_orig(f, id, face);
}
} // namespace voice
void reach_install() // S8.2: the attack test hook (pts::test_hook), both builds
{
	static const uint8_t pro[] = { 0x48, 0x89, 0x54, 0x24, 0x10, 0x53, 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x48 };
	void *fn = reinterpret_cast<void *>(t7::exe_base() + 0x6DA680);
	if (coex::cmp(fn, pro, sizeof pro) != 0 || MH_CreateHook(fn, reinterpret_cast<void *>(&pts::test_hook), reinterpret_cast<void **>(&pts::g_test)) != MH_OK ||
		MH_EnableHook(fn) != MH_OK)
		logf("secret: attack test hook not installed (exe+6DA680) - her charge / wall stomp keep their own reach");
}
void voice_install()
{
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x83, 0xB9, 0xD4, 0x00, 0x00, 0x00, 0x02 };
	void *fn = reinterpret_cast<void *>(t7::exe_base() + 0x793620);
	if (coex::cmp(fn, pro, sizeof pro) != 0 || MH_CreateHook(fn, reinterpret_cast<void *>(&voice::hook), reinterpret_cast<void **>(&voice::g_orig)) != MH_OK ||
		MH_EnableHook(fn) != MH_OK)
		logf("secret: voice hook not installed (exe+793620) - the host's voice may sound in her fight");
}


// W6 6b step 4 M3 (2026-12-07, author: "her bone lengths should be permanent for the boss fight, not affecting
// Jack-7"): HER bone lengths in the game's own bone matrices. The game builds every fighter's body from a common base
// skeleton x per-character scales whatever mesh is worn, and Unreal draws the mesh from these matrices (measured: one
// frame behind, positions included) - so with Jack-7's lengths her parts sat packed around Jack-sized joints. After
// the matrix builder and again after the head-tracking stage (warmup.hpp g_mats_post) each of her 19 body slots gets
// her own local offset (secret_boss_len.inc, made by tools/w6m/m3_build.py: mm in the parent slot's frame) and its
// world matrix is rebuilt = local x the parent's world (the game's own relation, exact in the captures). The body below
// the root can be raised by kRaiseMm (her front feet sat a little under the floor - author's test M3e).
// ONLY while: the boss fight runs, her side plays her moveset, and her model is really worn (secret::model's preset
// entry is patched - a missing / failed model file leaves the stand-in at its own lengths). Jack-7 elsewhere: never.
namespace len {
constexpr float kData[] = { // lift, then 20 x 3
#include "secret_boss_len.inc"
};
}
// M4 (2026-12-07): her FRONT legs = two 3-joint anchor chains, animated by extra channels of her animations that the
// game does not read (T7 drives 22 slots only). Their pose per move and frame is a table (secret_boss_anchors.inc,
// tools/w6m/m3_build.py: relative to her hip) and they ride on six driven slots with no mesh of hers below them (B3,
// author 2026-12-07): Neck, Head, both hands, both toes (kAnchSlot; her head mesh rides the chest, her hand meshes the
// forearms). Each frame such a slot's world = the table's pose x the Hip slot's world, its local = world x the
// parent's world^-1. (M4's first carriers Spine1 / shoulders had her chest and arms below them: the game's
// move-change build mixed their values in - a flicker at every animation change, M4b-M4k.)
namespace anch {
#include "secret_boss_anchors.inc"
}
// M5 (author 2026-12-08): her rear legs + arms from her OWN animations (secret_boss_body.inc, tools/w6m/m5_body_*.py).
// Once her lengths are written the game re-solves her rear legs 18-25 deg off (the right foot crossed under her) and
// bends her arm channels its own way. Per move + frame (the front-leg table's frames): the slot's world = the table's
// pose x its parent slot's world (Hip for the legs, Spine2 for the arms). Moves without her animation keep the game's.
namespace bodyt {
#include "secret_boss_body.inc"
}
// S8.4 (2026-12-12): the parts our tables pose (front legs M4, rear legs + arms M5) blend into a new MOVE over
// kBlendFrames game frames, as the game blends the rest of her body (capture: the stomp 201 cut into her stance = both
// front feet 0.8-0.96 m in one frame). Not M4e's "from a frozen pose" (the legs trailed the new move): the offset
// between the old pose and the new move's pose fades out while the new move already plays (offset blend). Only at a
// change of move, never at a frame jump inside one.
namespace mblend {
constexpr int kBlendFrames = 6;
void qmul(const float *a, const float *b, float *o) // quaternions (x, y, z, w), a x b
{
	o[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
	o[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
	o[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
	o[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
}
void qnorm(float *q)
{
	const float n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
	if (n > 1e-6f)
		for (int i = 0; i < 4; ++i)
			q[i] /= n;
}
template <int N> struct State
{
	float out[N][7], oq[N][4], op[N][3];
	int k = 0, nb = 0, last_mv = -1;
	bool have = false;
};
// one game frame: tg = this frame's table pose (quaternion + mm); s.out = what to show
template <int N> void step(State<N> &s, int mv, float (*tg)[7])
{
	for (int b = 0; b < N; ++b)
		qnorm(tg[b]);
	const int nb = kBlendFrames;
	if (s.have && mv != s.last_mv && nb > 0)
	{
		for (int b = 0; b < N; ++b)
		{
			const float inv[4] = { -tg[b][0], -tg[b][1], -tg[b][2], tg[b][3] };
			qmul(s.out[b], inv, s.oq[b]);
			qnorm(s.oq[b]);
			if (s.oq[b][3] < 0)
				for (int i = 0; i < 4; ++i)
					s.oq[b][i] = -s.oq[b][i];
			for (int i = 0; i < 3; ++i)
				s.op[b][i] = s.out[b][4 + i] - tg[b][4 + i];
		}
		s.k = 0, s.nb = nb;
	}
	else if (!s.have)
		s.k = s.nb = 0;
	if (s.k < s.nb)
		++s.k;
	float t = s.nb > 0 ? float(s.k) / float(s.nb) : 1.0f;
	t = t * t * (3 - 2 * t);
	for (int b = 0; b < N; ++b)
	{
		if (t >= 1.0f)
		{
			memcpy(s.out[b], tg[b], sizeof tg[b]);
			continue;
		}
		float q[4] = { s.oq[b][0] * (1 - t), s.oq[b][1] * (1 - t), s.oq[b][2] * (1 - t), s.oq[b][3] * (1 - t) + t };
		qnorm(q);
		qmul(q, tg[b], s.out[b]);
		qnorm(s.out[b]);
		for (int i = 0; i < 3; ++i)
			s.out[b][4 + i] = tg[b][4 + i] + s.op[b][i] * (1 - t);
	}
	s.last_mv = mv, s.have = true;
}
}
constexpr int kRaiseMm = 600; // the body below the root raised, mm (game world up); the author's pick 2026-12-07
constexpr int kLenParent[22] = { -1, 0, 1, 0, 2, 4, 2, 6, 7, 8, 2, 10, 11, 12, 3, 14, 15, 3, 17, 18, 16, 19 };
// rows convention (point x M): a x b, and the inverse of a rigid one
void mat_mul(const float *a, const float *b, float *o)
{
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c < 4; ++c)
			o[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + a[r * 4 + 3] * b[12 + c];
}
void mat_inv_rigid(const float *a, float *o)
{
	for (int r = 0; r < 3; ++r)
	{
		for (int c = 0; c < 3; ++c)
			o[r * 4 + c] = a[c * 4 + r];
		o[r * 4 + 3] = 0;
	}
	for (int c = 0; c < 3; ++c)
		o[12 + c] = -(a[12] * o[c] + a[13] * o[4 + c] + a[14] * o[8 + c]);
	o[15] = 1;
}
float g_game[22][40], g_ours[22][40]; // the game's values / what we wrote, last pass
// S8.4 (2026-12-12): a move's timer runs 1..its length; the tables hold frames 0..length-1. "timer % count" showed
// the FIRST frame on a move's last frame (walk 118 / 122 frame 36: a one-frame leg spike) and ran one frame ahead of
// the game's body everywhere. Now timer - 1 (loops still wrap).
int frame_index(int tf, int count)
{
	if (count <= 0)
		return 0;
	return tf > 0 ? (tf - 1) % count : 0;
}
uintptr_t g_last = 0;
bool g_have = false;
// her front legs into the six slots (m = the 22 slots, lengths already applied)
void anchors_apply(float (*m)[40])
{
	int mv = cur_id(), tf = 0;
	t7::rd(me() + 0x1D4, tf);
	int ai = mv >= 0 && mv < anch::kAnchMoves ? anch::kAnchMoveAnim[mv] : -1, fr = 0;
	if (ai < 0)
		ai = anch::kAnchIdle;
	else
		fr = frame_index(tf, anch::kAnchCount[ai]);
	// S8.4: the pose advances once per game frame (the move + its timer), whichever hook pass comes first; at a change
	// of move it blends in (mblend: the offset from the old pose fades out over mblend::kBlendFrames game frames)
	static mblend::State<anch::kAnchBones> bs;
	static float (&out)[anch::kAnchBones][7] = bs.out;
	static int last_key = INT_MIN;
	const int key = mv * 4096 + (tf & 4095);
	if (!g_have)
		bs.have = false; // a new fight / the model was off: start from the table
	if (key != last_key || !bs.have)
	{
		float tg[anch::kAnchBones][7];
		for (int b = 0; b < anch::kAnchBones; ++b)
		{
			const short *e = anch::kAnchData[(anch::kAnchStart[ai] + fr) * anch::kAnchBones + b];
			for (int i = 0; i < 4; ++i)
				tg[b][i] = e[i] / 32767.0f;
			for (int i = 4; i < 7; ++i)
				tg[b][i] = float(e[i]);
		}
		mblend::step(bs, mv, tg);
		last_key = key;
	}
	const float *hip = m[3] + 16;
	float neww[anch::kAnchBones][16];
	for (int b = 0; b < anch::kAnchBones; ++b)
	{
		const float *e = out[b];
		float x = e[0], y = e[1], z = e[2], w = e[3];
		const float n = std::sqrt(x * x + y * y + z * z + w * w);
		x /= n, y /= n, z /= n, w /= n;
		const float R[3][3] = { { 1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w) },
			{ 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w) },
			{ 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y) } };
		float q[16]; // rows convention: the rotation transposed, the translation in row 3
		for (int r = 0; r < 3; ++r)
		{
			for (int c = 0; c < 3; ++c)
				q[r * 4 + c] = R[c][r];
			q[r * 4 + 3] = 0;
		}
		q[12] = e[4], q[13] = e[5], q[14] = e[6], q[15] = 1;
		mat_mul(q, hip, neww[b]);
	}
	for (int b = 0; b < anch::kAnchBones; ++b) // B3: Head is a carrier under the carrier Neck - all worlds first
		memcpy(m[anch::kAnchSlot[b]] + 16, neww[b], sizeof neww[b]);
	for (int b = 0; b < anch::kAnchBones; ++b)
	{
		const int s = anch::kAnchSlot[b];
		float inv[16];
		mat_inv_rigid(m[kLenParent[s]] + 16, inv);
		mat_mul(m[s] + 16, inv, m[s]); // its local
	}
	for (int c = 0; c < 22; ++c) // game children of a moved slot keep their world
		for (int b = 0; b < anch::kAnchBones; ++b)
			if (kLenParent[c] == anch::kAnchSlot[b])
			{
				float inv[16];
				mat_inv_rigid(m[kLenParent[c]] + 16, inv);
				mat_mul(m[c] + 16, inv, m[c]);
			}
}
// one table entry {qx, qy, qz, qw x 32767, tx, ty, tz mm} -> a rows-convention matrix
void entry_rows_f(const float *e, float *q)
{
	float x = e[0], y = e[1], z = e[2], w = e[3];
	const float n = std::sqrt(x * x + y * y + z * z + w * w);
	x /= n, y /= n, z /= n, w /= n;
	const float R[3][3] = { { 1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w) },
		{ 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w) },
		{ 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y) } };
	for (int r = 0; r < 3; ++r)
	{
		for (int c = 0; c < 3; ++c)
			q[r * 4 + c] = R[c][r];
		q[r * 4 + 3] = 0;
	}
	q[12] = e[4], q[13] = e[5], q[14] = e[6], q[15] = 1;
}
void entry_rows(const short *e, float *q)
{
	const float f[7] = { e[0] / 32767.0f, e[1] / 32767.0f, e[2] / 32767.0f, e[3] / 32767.0f, float(e[4]), float(e[5]), float(e[6]) };
	entry_rows_f(f, q);
}
// M5: her rear legs / arms into their slots (before the front legs: the hands / toes carriers are measured from them)
void body_apply(float (*m)[40])
{
	constexpr bool legs = true, arms = true; // M5: both from her animation (author-tested)
	int mv = cur_id(), tf = 0;
	t7::rd(me() + 0x1D4, tf);
	const int ai = mv >= 0 && mv < anch::kAnchMoves ? anch::kAnchMoveAnim[mv] : -1;
	static mblend::State<bodyt::kBodyBones> bs;
	static int last_key = INT_MIN;
	if (!g_have)
		bs.have = false;
	if (ai < 0)
		return void(bs.have = false); // not one of her animations: the game's pose (no blend from a stale one)
	const int fr = frame_index(tf, anch::kAnchCount[ai]);
	const int key = mv * 4096 + (tf & 4095);
	if (key != last_key || !bs.have) // S8.4: once per game frame, blended into a new move
	{
		float tg[bodyt::kBodyBones][7];
		for (int b = 0; b < bodyt::kBodyBones; ++b)
		{
			const short *e = bodyt::kBodyData[(anch::kAnchStart[ai] + fr) * bodyt::kBodyBones + b];
			for (int i = 0; i < 4; ++i)
				tg[b][i] = e[i] / 32767.0f;
			for (int i = 4; i < 7; ++i)
				tg[b][i] = float(e[i]);
		}
		mblend::step(bs, mv, tg);
		last_key = key;
	}
	bool moved[22] = {};
	for (int b = 0; b < bodyt::kBodyBones; ++b)
	{
		if (b < bodyt::kBodyLegs ? !legs : !arms)
			continue;
		float q[16];
		entry_rows_f(bs.out[b], q);
		const int s = bodyt::kBodySlot[b];
		mat_mul(q, m[bodyt::kBodyParent[b]] + 16, m[s] + 16);
		moved[s] = true;
	}
	for (int c = 1; c < 22; ++c) // locals from the worlds: the moved slots + the slots under them (worlds kept)
		if (moved[c] || moved[kLenParent[c]])
		{
			float inv[16];
			mat_inv_rigid(m[kLenParent[c]] + 16, inv);
			mat_mul(m[c] + 16, inv, m[c]);
		}
}
bool guarded_write(uintptr_t dst, const void *src, size_t n)
{
	__try { memcpy(reinterpret_cast<void *>(dst), src, n); return true; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void mats_pre(int idx, uintptr_t mats) // before the game builds the next frame: its own values back
{
	if (idx == g_side)
		turn_pre(); // S8.4: a turn left early commits before this frame's build
	if (!g_have || mats != g_last || idx != g_side)
		return;
	float m[22][40];
	if (!t7::safe_copy(m, mats, sizeof m))
		return;
	// M4h (probe machine_snap.bin, 2026-12-07): between our last pass and the next build the game moves her for the new
	// frame - every world shifted by her movement (and the hands' locals redone) - so a whole-slot compare never
	// matched and nothing was ever given back here. A slot whose LOCAL still is ours gets the game's local back; its
	// world gets the game's rotation and the game's position plus that same shift.
	bool any = false;
	for (int s = 0; s < 22; ++s)
		if (std::memcmp(m[s], g_ours[s], 16 * sizeof(float)) == 0 && std::memcmp(g_ours[s], g_game[s], 16 * sizeof(float)) != 0)
		{
			float sh[3];
			for (int k = 0; k < 3; ++k)
				sh[k] = m[s][16 + 12 + k] - g_ours[s][16 + 12 + k];
			memcpy(m[s], g_game[s], 32 * sizeof(float));
			for (int k = 0; k < 3; ++k)
				m[s][16 + 12 + k] += sh[k];
			any = true;
		}
	if (any)
		guarded_write(mats, m, sizeof m);
}
// S2.4 (2026-12-09): her fists are skinned to finger bones (R_Index3 / L_Index3: leaves, so Unreal can hide one alone;
// tools/w6m/m3_build.py REBIND). Unreal draws the finger bones from the game's hand slots (buffer slots 22-40 = right
// hand, 41-59 = left, LOCAL halves; S2.4 probe), so each build sets the Index3 local to put the fist where it sat on
// its forearm (kFistRel), turned about her wrist in her own animations (kWristData):
//   Index3 local = Rel x Wrist x inv(Index2 x Index1 x FingerBase x hand slot locals)  (the forearm cancels out)
// Only Index3 is written; its world is redone too (= local x its parent's world).
bool g_in_late = false; // fighter(): our late pass is running
// S2.4b (2026-12-09): a fixed turn of each fist about her wrist, degrees [right, left][twist, up / down, in / out]
// (kFistAxis: + = far end up / away from her chest), applied before her wrist turn so it rides with the hand. The
// author set them by eye with dev F1 sliders (2026-12-09): both fists only need a twist.
constexpr int kFistDeg[2][3] = { { -88, 0, 0 }, { -116, 0, 0 } };
// the fixed turn as a rows-convention matrix in the forearm slot's frame: x' = (x - pivot) R + pivot
void fist_fix(const int *degs, int side, float *o)
{
	float R[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 }; // columns convention while composing (v' = R v)
	for (int k = 0; k < 3; ++k)
	{
		const int deg = degs[k];
		if (deg == 0)
			continue;
		const float *a = bodyt::kFistAxis[side][k], t = deg * 0.017453293f, c = std::cos(t), s = std::sin(t);
		float A[9]; // Rodrigues: c I + s [a]x + (1 - c) a a^T
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j)
				A[i * 3 + j] = (i == j ? c : 0.0f) + (1 - c) * a[i] * a[j];
		A[1] -= s * a[2], A[2] += s * a[1], A[3] += s * a[2], A[5] -= s * a[0], A[6] -= s * a[1], A[7] += s * a[0];
		float N[9]; // applied after the earlier ones: N = A x R
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j)
				N[i * 3 + j] = A[i * 3] * R[j] + A[i * 3 + 1] * R[3 + j] + A[i * 3 + 2] * R[6 + j];
		memcpy(R, N, sizeof R);
	}
	const float *p = bodyt::kWristPivot[side];
	for (int r = 0; r < 3; ++r) // rows convention = the transpose
	{
		for (int c = 0; c < 3; ++c)
			o[r * 4 + c] = R[c * 3 + r];
		o[r * 4 + 3] = 0;
	}
	for (int c = 0; c < 3; ++c)
		o[12 + c] = p[c] - (p[0] * o[c] + p[1] * o[4 + c] + p[2] * o[8 + c]);
	o[15] = 1;
}
// S3a (2026-12-09): her guns ride the next leaf of each hand (R_Middle3 / L_Middle3, chain FingerBase > Middle >
// Middle1 > Middle2), placed like the fists, with the fists' fixed turn (the author kept it for the guns).
// S3a fix (author 2026-12-09: fists and guns floated a little off her wrists): each piece moved along the forearm ->
// wrist axis, mm [fist, gun][right, left]; - = in towards the arm. The author's values, set by eye with dev F1 sliders.
constexpr int kPieceOut[2][2] = { { -305, -305 }, { -211, -211 } };
// S3b (2026-12-09): a fired fist flies on the game's own projectile (proj::rocket): each build the fist keeps its pose
// from the moment it left the arm, turned so its long axis points along the flight, its centre on the projectile's
// point (slot +0x00, the bone buffer's world mm - the game places projectiles from a fighter's bone positions there),
// eased in from where it was over kFlyEase frames. [right, left]; game thread only.
struct Attached { bool ok; float W[16], c[3], a[3]; }; // the fist on the arm, last build: Index3 world, centre, long axis
struct Fly { bool on, placed; int slot, n, hp0, wait; float closest; uint64_t row; float W0[16], c0[3], a0[3], pos[3], dir[3], start[3]; };
Attached g_att[2] = {};
Fly g_fly[2] = {};
// S3 hide fix (2026-12-09, author's dumps: Unreal's HideBoneByName from our game-thread call raced UE's parallel anim
// evaluation of her mesh -> use-after-free on a worker): a hidden piece is hidden in the bone data we already write -
// its bone shrunk to kHideScale (author-tested: the engine keeps a bone's size from the buffer). No engine call. Bit per
// piece [right fist, left fist, right gun, left gun], set by parts::tick (game thread, top of the frame).
std::atomic<int> g_hide_want{ 0 };
constexpr float kHideScale = 0.001f;
constexpr int kFlyEase[2] = { 5, 3 }; // [right, left]: the left launch 1.5x faster (author 2026-12-09)
// rows convention: the turn taking unit a onto unit b, scaled by s (0..1)
void turn_onto(const float *a, const float *b, float s, float *R)
{
	float k[3] = { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
	const float sn = std::sqrt(k[0] * k[0] + k[1] * k[1] + k[2] * k[2]), cs = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	float ang = std::atan2(sn, cs);
	if (sn < 1e-5f) // parallel: none; opposite: about any axis across a
	{
		if (cs > 0)
			ang = 0;
		k[0] = std::fabs(a[0]) < 0.9f ? 0.0f : -a[1], k[1] = std::fabs(a[0]) < 0.9f ? -a[2] : a[0], k[2] = std::fabs(a[0]) < 0.9f ? a[1] : 0.0f;
	}
	const float kn = std::sqrt(k[0] * k[0] + k[1] * k[1] + k[2] * k[2]);
	if (kn > 0)
		k[0] /= kn, k[1] /= kn, k[2] /= kn;
	const float t = ang * s, c = std::cos(t), sv = std::sin(t);
	for (int i = 0; i < 3; ++i) // columns Rodrigues, stored transposed (rows convention)
		for (int j = 0; j < 3; ++j)
		{
			float v = (i == j ? c : 0.0f) + (1 - c) * k[i] * k[j];
			const int e = (i * 3 + j);
			if (e == 1) v -= sv * k[2];
			if (e == 2) v += sv * k[1];
			if (e == 3) v += sv * k[2];
			if (e == 5) v -= sv * k[0];
			if (e == 6) v -= sv * k[1];
			if (e == 7) v += sv * k[0];
			R[j * 3 + i] = v;
		}
}
void fists_apply(uintptr_t mats, const float (*m)[40])
{
	int mv = cur_id(), tf = 0;
	t7::rd(me() + 0x1D4, tf);
	const int ai = mv >= 0 && mv < anch::kAnchMoves ? anch::kAnchMoveAnim[mv] : -1;
	const int fr = ai >= 0 ? frame_index(tf, anch::kAnchCount[ai]) : 0; // S8.4: same frame as the arms
	static constexpr int kChain[2][4] = { { 0, 4, 5, -1 }, { 0, 7, 8, 9 } }; // to Index3 (slot 6) / Middle3 (slot 10)
	static constexpr int kSlot[2] = { 6, 10 };
	bool done = false;
	for (int side = 0; side < 2; ++side)
	{
		float h[11][40]; // FingerBase, Thumb1-3, Index1-3, Middle, Middle1-3 of this hand
		const uintptr_t at = mats + (22 + side * 19) * 0xA0;
		if (!t7::safe_copy(h, at, sizeof h))
			continue;
		float wr[16]; // her wrist turn this frame (identity outside her animations)
		if (ai >= 0)
			entry_rows(bodyt::kWristData[(anch::kAnchStart[ai] + fr) * 2 + side], wr);
		for (int pc = 0; pc < 2; ++pc) // 0 = the fist, 1 = the gun
		{
			int deg[3];
			for (int k = 0; k < 3; ++k)
				deg[k] = kFistDeg[side][k];
			float a[16], b[16], c[16], x[16], y[16], pw[16];
			memcpy(a, m[bodyt::kFistHandSlot[side]], sizeof a); // the chain's locals x the hand slot's local
			memcpy(pw, m[bodyt::kFistHandSlot[side]] + 16, sizeof pw); // ... x the hand slot's world
			for (int i = 0; i < 4 && kChain[pc][i] >= 0; ++i)
			{
				mat_mul(h[kChain[pc][i]], a, b), memcpy(a, b, sizeof a);
				mat_mul(h[kChain[pc][i]], pw, b), memcpy(pw, b, sizeof pw);
			}
			mat_inv_rigid(a, b); // = inv(the piece's parent relative to the forearm)
			fist_fix(deg, side, x); // the piece's turn in the forearm frame: its fixed turn + distance, then her wrist
			if (const int d = kPieceOut[pc][side]; d != 0)
				for (int k = 0; k < 3; ++k)
					x[12 + k] += d * bodyt::kFistAxis[side][0][k];
			if (ai >= 0)
				mat_mul(x, wr, y);
			else
				memcpy(y, x, sizeof y);
			mat_mul(pc == 0 ? bodyt::kFistRel[side] : bodyt::kGunRel[side], y, c);
			float *L = h[kSlot[pc]];
			mat_mul(c, b, L);
			mat_mul(L, pw, L + 16);
			if (pc == 0)
			{
				Fly &fl = g_fly[side];
				if (!fl.on || !fl.placed)
				{
					float xw[16]; // the forearm frame -> world, with the fist's turn: its centre and long axis now
					mat_mul(y, m[side == 0 ? 8 : 12] + 16, xw);
					const float *cf = bodyt::kFistCenter[side], *ax = bodyt::kFistAxis[side][0];
					Attached &at_ = g_att[side];
					memcpy(at_.W, L + 16, sizeof at_.W);
					for (int k = 0; k < 3; ++k)
						at_.c[k] = cf[0] * xw[k] + cf[1] * xw[4 + k] + cf[2] * xw[8 + k] + xw[12 + k],
						at_.a[k] = ax[0] * xw[k] + ax[1] * xw[4 + k] + ax[2] * xw[8 + k];
					at_.ok = true;
				}
				else
				{
					// world = W0 x M, M: x -> (x - c0) R + p (R turns the long axis onto the flight; both eased in)
					const float s = fl.n >= kFlyEase[side] ? 1.0f : float(fl.n) / kFlyEase[side];
					float R[9], M[16] = {}, p[3];
					turn_onto(fl.a0, fl.dir, s, R);
					for (int k = 0; k < 3; ++k)
						p[k] = fl.pos[k] + (fl.c0[k] - fl.start[k]) * (1 - s);
					for (int r = 0; r < 3; ++r)
						for (int k = 0; k < 3; ++k)
							M[r * 4 + k] = R[r * 3 + k];
					for (int k = 0; k < 3; ++k)
						M[12 + k] = p[k] - (fl.c0[0] * R[k] + fl.c0[1] * R[3 + k] + fl.c0[2] * R[6 + k]);
					M[15] = 1;
					float Wt[16], ipw[16];
					mat_mul(fl.W0, M, Wt);
					mat_inv_rigid(pw, ipw);
					mat_mul(Wt, ipw, L);
					memcpy(L + 16, Wt, sizeof Wt);
				}
			}
			if ((g_hide_want.load() >> (pc * 2 + side)) & 1) // hidden: its axes x kHideScale, its origin stays
			{
				for (int r = 0; r < 3; ++r)
					for (int k = 0; k < 3; ++k)
						L[r * 4 + k] *= kHideScale;
				mat_mul(L, pw, L + 16);
			}
			done |= guarded_write(at + kSlot[pc] * 0xA0, L, 32 * sizeof(float)); // placed in every pass (S8.4)
		}
	}
	(void)done;
}
// S4.4 (2026-12-09): her missile pod opens in her cannon move 146 (author: "cannon move only. Follow the original times
// as close as possible"). The pod's 7 pieces ride spare finger bones of her RIGHT hand (Ring, Ring1-3, Pinky, Pinky1-2;
// tools/w6m/m3_build.py REBIND) and follow the pod's own baked track (ADDITIONAL 3 5.2: 101 frames - base and tubes
// tilt 1-33, two tubes slide out to 70, the covers open 71-93; tools/w6m/s44_pod_build.py): piece world = kPodRel x
// track(frame) x the Spine2 slot's world. Our model's rest pose = the track at frame ~30 (its frames 0-29 lower the pod
// 58 deg and raise it back): the rest pose is held until then. Track frame = her move frame;
// after the move the track plays back to its rest, 1 frame a game frame. proj::shells_tick sets g_pod_f (-1 = rest).
// S4.3: each falling cannon shell shows the shell mesh, nose down at the drop's point, (the original's size).
// S4.3b (author 2026-12-09: "the shells should appear rising upwards out of the pod as they are first fired"): at the
// launch 3 shells rise out of the pod's 3 tubes (proj::shells_tick). 5 copies on finger LEAVES (left Thumb3 / Ring3 /
// Pinky3, right Thumb3 / Pinky3 - the right Pinky3 hangs below a pod piece); a copy not in use is shrunk into its finger.
// S4.4b (author 2026-12-09: the pod opened too late): the track runs on GAME frames since 146 started (146 itself runs
// at half speed early on - the shell leaves at game frame 139 = move frame 65).
namespace podt {
#include "secret_boss_pod.inc"
}
std::atomic<int> g_pod_f{ -1 }; // track frame (-1 rest)
// S8.6 (2026-12-12; the project log "S8.6 research", author: "pursue a building of both A and B"): the pod RESTS at its track's
// frame 0 (folded 58 deg back, the tubes 0.46 m lower - where its only animation starts); 146 now plays the whole track
// (the unfolding of frames 0-29 was never seen) and folds back to frame 0 after.
int pod_lo() { return 0; } // S8.6: the pod rests folded (author-tested)
struct ShellVis { bool on; float p[3], d[3]; }; // nose tip point (mm) + the nose's direction (unit)
ShellVis g_shell_vis[podt::kShells] = {};      // game thread: proj::shells_tick writes, mats_post reads
float g_tube_p[3][3], g_tube_d[3][3];          // each tube's mouth + outward axis in the world, last build
float g_tube_W[3][16];                         // each tube piece's world (rows convention), last build
bool g_tube_ok = false;
constexpr int kHandPar[19] = { -1, 0, 1, 2, 0, 4, 5, 0, 7, 8, 9, 7, 11, 12, 13, 11, 15, 16, 17 };
constexpr float kShellPark = 40.0f; // a parked shell's nose this far inside its tube's mouth, mm
// the inverse of an affine one (rows convention; its 3x3 may carry a scale - the shrunk pieces)
void mat_inv_affine(const float *a, float *o)
{
	const float m00 = a[0], m01 = a[1], m02 = a[2], m10 = a[4], m11 = a[5], m12 = a[6], m20 = a[8], m21 = a[9], m22 = a[10];
	const float c00 = m11 * m22 - m12 * m21, c01 = m12 * m20 - m10 * m22, c02 = m10 * m21 - m11 * m20;
	const float det = m00 * c00 + m01 * c01 + m02 * c02, id = std::fabs(det) > 1e-20f ? 1.0f / det : 0.0f;
	o[0] = c00 * id, o[1] = (m02 * m21 - m01 * m22) * id, o[2] = (m01 * m12 - m02 * m11) * id, o[3] = 0;
	o[4] = c01 * id, o[5] = (m00 * m22 - m02 * m20) * id, o[6] = (m02 * m10 - m00 * m12) * id, o[7] = 0;
	o[8] = c02 * id, o[9] = (m01 * m20 - m00 * m21) * id, o[10] = (m00 * m11 - m01 * m10) * id, o[11] = 0;
	for (int c = 0; c < 3; ++c)
		o[12 + c] = -(a[12] * o[c] + a[13] * o[4 + c] + a[14] * o[8 + c]);
	o[15] = 1;
}
// a hand's 19 worlds from its slot's world and the locals in the buffer (hand 0 right, 1 left)
bool hand_chain(uintptr_t mats, const float (*m)[40], int hand, float (*h)[40], float (*wld)[16])
{
	if (!t7::safe_copy(h, mats + (22 + 19 * hand) * 0xA0, 19 * 0xA0))
		return false;
	for (int k = 0; k < 19; ++k)
		mat_mul(h[k], kHandPar[k] < 0 ? m[bodyt::kFistHandSlot[hand]] + 16 : wld[kHandPar[k]], wld[k]);
	return true;
}
void pod_apply(uintptr_t mats, const float (*m)[40])
{
	float h[19][40], wld[19][16]; // the game's chain from the hand slot's world (as fists_apply), then ours for the pod pieces
	if (!hand_chain(mats, m, 0, h, wld))
		return;
	const uintptr_t at = mats + 22 * 0xA0; // the right hand's 19
	const int lo = pod_lo(), f = g_pod_f.load() < 0 ? lo : g_pod_f.load(); // S8.6: -1 (no tick yet) = at rest
	bool done = false;
	for (int k = 0; k < podt::kPodPieces; ++k)
	{
		const int s = podt::kPodSlot[k];
		float E[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }, t[16], W[16], ip[16];
		if (f >= lo && f < podt::kPodFrames)
			for (int r = 0; r < 4; ++r)
				for (int c = 0; c < 3; ++c)
					E[r * 4 + c] = podt::kPodTrack[f][k][r * 3 + c];
		mat_mul(podt::kPodRel[k], E, t);
		mat_mul(t, m[2] + 16, W);
		if (k >= 1 && k <= 3) // the tubes: where a rising shell leaves
		{
			memcpy(g_tube_W[k - 1], W, sizeof W);
			const float *mp = podt::kTubeMouth[k - 1], *ax = podt::kTubeAxis[k - 1];
			for (int c = 0; c < 3; ++c)
				g_tube_p[k - 1][c] = mp[0] * W[c] + mp[1] * W[4 + c] + mp[2] * W[8 + c] + W[12 + c],
				g_tube_d[k - 1][c] = ax[0] * W[c] + ax[1] * W[4 + c] + ax[2] * W[8 + c];
			g_tube_ok = true;
		}
		mat_inv_affine(wld[kHandPar[s]], ip); // its parent: the game's (Ring's: Middle) or a pod piece placed above
		mat_mul(W, ip, h[s]);
		memcpy(h[s] + 16, W, sizeof W), memcpy(wld[s], W, sizeof W);
		done |= guarded_write(at + s * 0xA0, h[s], 32 * sizeof(float));
	}
	(void)done;
}
// S5b (2026-12-10; author: "the head rides the tip of the neck", "match the original's idle exactly", "a simple beam
// plus floor ring"): her neck's 4 segments ride spare LEFT-hand finger bones (Ring, Ring1, Ring2, Pinky - the mirror of
// the pod's set; tools/w6m/m2_export_idle.py NECK), her head rides the last one. Segment world = kNeckRel x
// kNeckTrack[frame] x the Spine2 slot's world (tools/w6m/s5b_neck_build.py: move 169's channels 29-36; the model's
// reference = the original's idle neck, 208 mm lower than the rig's rest - every other move holds that pose). Frame =
// her move frame in 169; when 169 is cut short with the neck out it folds back the way it came out (8 frames a game
// frame). The laser: the floor ring on Pinky1 (flat, scaled to the hit radius) while a mark is on (proj::neck_tick);
// the beam (a tube whose near end rides Pinky2 - put on her head, along the beam - and whose far end rides the ring's
// centre) while the neck is out (169 frames 160-330) and a mark is on. A piece not shown is shrunk (x 0.001): the
// ring into her chest, the beam under the floor at the mark (its far end stays on the ring) or into her chest.
namespace neckt {
#include "secret_boss_neck.inc"
}
struct NeckVis { bool ring, beam; float p[3], scale; int level; }; // the mark on the floor (mm), the ring's scale; beam: until the floor gives way (S8.14); level: the ring copy shown (Build 3: 0 = the full ring, k = the k-th fainter one)
NeckVis g_neck_vis = {};                          // game thread: proj::neck_tick writes, mats_post reads
constexpr int kBeamFrom = 160, kBeamTo = 330, kNeckOut = 80, kNeckFold = 8;
int neck_frame()
{
	static int shown = 0, last_key = INT_MIN;
	const int mv = cur_id();
	int tf = 0;
	t7::rd(me() + 0x1D4, tf);
	const int key = mv * 4096 + (tf & 4095);
	if (key == last_key) // the same game frame (the builder and the stage pass both build)
		return shown;
	last_key = key;
	if (mv == 169)
		shown = std::clamp(tf, 0, neckt::kNeckFrames - 1);
	else if (shown > kNeckOut && shown < 340) // cut short with the neck out: fold it back the way it came out
		shown = std::min(shown, kBeamFrom) - kNeckFold, shown = shown <= kNeckOut ? 0 : shown;
	else
		shown = 0;
	return shown;
}
// S8.5 (2026-12-12; the project log "S8.5 research", author: "build the S8.5 lab build with both A and B"). Since B3 her head
// was rigid on her chest (the Neck / Head slots carry her front legs; the game's own head tracking turns those).
// A - her head's own motion: her animations move it (channels 7 / 8: in her side-on stance the head is turned back
//     18.5 deg to the front, walks keep it straight while the chest sways, turns lead with it, attacks nod up to
//     70-86 deg). tools/w6m/s85_head_build.py -> kHeadData, one pose a frame of the head against the chest; the head's
//     bone (the last neck segment's, L_Pinky) = its place on the chest x that pose x the Spine2 slot's world. Blended
//     at a change of move like the legs / arms (S8.4). Identity (= as before) in 169 (the head rides the neck out) and
//     in moves that are not hers.
// B - head tracking on top (ours: no data shows the original doing it): in her stance, walks and turns (113-132) the
//     head turns about the head joint toward the player's head (the other fighter's Head slot) - sideways about the
//     world's up axis, then up / down - within limits, at most kRate10 / 10 deg a game frame (the game's own look-at:
//     ~1.95), easing in on the target. A player further round than kBehind is not looked for (straight ahead). In
//     every other move the turn fades out within kFade frames.
namespace headt {
#include "secret_boss_head.inc"
}
namespace headtrk {
constexpr int kYawMax = 60, kPitchMax = 30, kRate10 = 20; // limits (deg), speed (0.1 deg a frame; author-tested S8.5)
constexpr float kRad = 0.01745329252f, kBehind = 110.0f * kRad;
constexpr int kFade = 12, kStale = 30;
float g_player[3] = {};  // the player's head (bone buffer world, mm) - game thread
int g_age = 1 << 20;     // her game frames since it was read
bool g_fresh = true;     // a new fight / her model just put on: no blend from stale state
float g_yaw = 0, g_pitch = 0, g_fade_y = 0, g_fade_p = 0; // the tracking turn now (rad); its fade-out steps
bool g_was = false;
void player_seen(uintptr_t mats) // mats_post, the other fighter's buffer
{
	float w[16];
	if (!t7::safe_copy(w, mats + 5 * 0xA0 + 16 * sizeof(float), sizeof w))
		return;
	for (int c = 0; c < 3; ++c)
		if (!std::isfinite(w[12 + c]))
			return;
	memcpy(g_player, w + 12, sizeof g_player), g_age = 0;
}
// her head's own pose against the chest this game frame (rows convention); *tick = a new game frame
void own(float *Q, bool *tick)
{
	static mblend::State<1> hs;
	static int last_key = INT_MIN;
	int mv = cur_id(), tf = 0;
	t7::rd(me() + 0x1D4, tf);
	const int ai = mv != 169 && mv >= 0 && mv < anch::kAnchMoves ? anch::kAnchMoveAnim[mv] : -1;
	const int key = mv * 4096 + (tf & 4095);
	if (g_fresh)
		hs.have = false, g_yaw = g_pitch = 0, g_was = false, g_fresh = false;
	*tick = key != last_key || !hs.have;
	if (*tick)
	{
		float tg[1][7] = { { 0, 0, 0, 1, 0, 0, 0 } };
		if (ai >= 0)
		{
			const short *e = headt::kHeadData[anch::kAnchStart[ai] + frame_index(tf, anch::kAnchCount[ai])];
			for (int i = 0; i < 4; ++i)
				tg[0][i] = e[i] / 32767.0f;
			for (int i = 4; i < 7; ++i)
				tg[0][i] = float(e[i]);
		}
		mblend::step(hs, ai >= 0 ? mv : -1, tg); // every move without a pose of hers counts as one (no blend between them)
		last_key = key;
	}
	entry_rows_f(hs.out[0], Q);
}
// a (row) vector turned about the unit axis k by ang
void turn(const float *k, float ang, const float *v, float *o)
{
	const float c = std::cos(ang), sn = std::sin(ang), d = (k[0] * v[0] + k[1] * v[1] + k[2] * v[2]) * (1 - c);
	const float x[3] = { k[1] * v[2] - k[2] * v[1], k[2] * v[0] - k[0] * v[2], k[0] * v[1] - k[1] * v[0] };
	for (int i = 0; i < 3; ++i)
		o[i] = v[i] * c + x[i] * sn + k[i] * d;
}
// HF = the head's frame on the chest (the neck track x her own pose x the Spine2 slot's world); W = the head bone's
// world in it, turned here toward the player. Angles: yaw = atan2(x, z) about the world's up (+y), pitch = asin(y).
void track(const float *HF, bool tick, float *W)
{
	float P[3], f[3];
	for (int c = 0; c < 3; ++c)
	{
		P[c] = headt::kHeadPivot[0] * HF[c] + headt::kHeadPivot[1] * HF[4 + c] + headt::kHeadPivot[2] * HF[8 + c] + HF[12 + c];
		f[c] = headt::kHeadFwd[0] * HF[c] + headt::kHeadFwd[1] * HF[4 + c] + headt::kHeadFwd[2] * HF[8 + c];
	}
	const float fl = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
	if (!(fl > 1e-4f))
		return;
	for (int c = 0; c < 3; ++c)
		f[c] /= fl;
	if (tick)
	{
		const int mv = cur_id();
		float t[3] = { g_player[0] - P[0], g_player[1] - P[1], g_player[2] - P[2] };
		const float tl = std::sqrt(t[0] * t[0] + t[1] * t[1] + t[2] * t[2]);
		const bool seen = g_age < kStale && tl > 100.0f;
		const bool active = seen && mv >= 113 && mv <= 132;
		float wy = 0, wp = 0;
		if (active)
		{
			wy = std::atan2(t[0], t[2]) - std::atan2(f[0], f[2]);
			wy = wy > 3.14159265f ? wy - 6.28318531f : wy < -3.14159265f ? wy + 6.28318531f : wy;
			wp = std::asin(std::clamp(t[1] / tl, -1.0f, 1.0f)) - std::asin(std::clamp(f[1], -1.0f, 1.0f));
			const float ym = kYawMax * kRad, pm = kPitchMax * kRad;
			if (std::fabs(wy) > kBehind)
				wy = wp = 0; // behind her: not looked for
			wy = std::clamp(wy, -ym, ym), wp = std::clamp(wp, -pm, pm);
		}
		const float rate = kRate10 * 0.1f * kRad;
		if (!active && g_was) // fade out within kFade frames (never slower than the tracking speed)
			g_fade_y = std::max(rate, std::fabs(g_yaw) / kFade), g_fade_p = std::max(rate, std::fabs(g_pitch) / kFade);
		g_was = active;
		auto go = [&](float &cur, float want, float fade) {
			const float err = want - cur;
			const float st = active ? std::min(rate, std::max(std::fabs(err) * 0.25f, 0.02f * kRad)) : fade;
			cur += std::clamp(err, -st, st);
		};
		go(g_yaw, wy, g_fade_y), go(g_pitch, wp, g_fade_p);
		if (g_age < (1 << 20))
			++g_age;
	}
	if (g_yaw == 0 && g_pitch == 0)
		return;
	const float up[3] = { 0, 1, 0 };
	float fy[3];
	turn(up, g_yaw, f, fy);
	float side[3] = { fy[1] * up[2] - fy[2] * up[1], fy[2] * up[0] - fy[0] * up[2], fy[0] * up[1] - fy[1] * up[0] }; // forward x up
	const float sl = std::sqrt(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]);
	const bool tilt = sl > 1e-3f && g_pitch != 0;
	if (tilt)
		for (int c = 0; c < 3; ++c)
			side[c] /= sl;
	for (int r = 0; r < 4; ++r)
	{
		float v[3] = { W[r * 4], W[r * 4 + 1], W[r * 4 + 2] }, o[3];
		if (r == 3)
			for (int c = 0; c < 3; ++c)
				v[c] -= P[c];
		turn(up, g_yaw, v, o);
		if (tilt)
			memcpy(v, o, sizeof v), turn(side, g_pitch, v, o);
		for (int c = 0; c < 3; ++c)
			W[r * 4 + c] = o[c] + (r == 3 ? P[c] : 0.0f);
	}
}
}
// S8b Build 2 (2026-12-12; the project log "S8b research passes", author: "please go ahead with build 2").
// S8.8 - the player's head looks at her head. The game's look-at exe+0x737110(fighter, its bone buffer) asks
// exe+0x731BF0(the fighter looked at, out, point 4 or 2, that fighter's bone buffer) where to look: bone slot 4 (Neck)
// or 2 of the other fighter. On her skeleton those slots carry her left front leg, so the player looked down beside
// her. Inside the PLAYER's look-at call, in her fights only, the answer for HER fighter becomes her drawn head's centre
// (neck_apply leaves it each build: the same bone-buffer space); the game's own turn limits and speed stay.
namespace lookat {
std::atomic<float> g_head[3];            // her drawn head's centre (bone buffer world, mm)
std::atomic<uint64_t> g_head_ms{ 0 };    // when neck_apply left it
thread_local bool t_player = false;      // inside the player's look-at call
using LookFn = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
using PointFn = float *(__fastcall *)(uintptr_t, float *, int, uintptr_t);
LookFn g_look_orig = nullptr;
PointFn g_point_orig = nullptr;
void head_seen(const float *H)
{
	for (int c = 0; c < 3; ++c)
		if (!std::isfinite(H[c]))
			return;
	for (int c = 0; c < 3; ++c)
		g_head[c].store(H[c], std::memory_order_relaxed);
	g_head_ms.store(GetTickCount64(), std::memory_order_relaxed);
}
uintptr_t __fastcall look_hook(uintptr_t f, uintptr_t buf, uintptr_t a3, uintptr_t a4)
{
	if (!ours() || f != opp())
		return g_look_orig(f, buf, a3, a4);
	t_player = true;
	const uintptr_t r = g_look_orig(f, buf, a3, a4);
	t_player = false;
	return r;
}
float *__fastcall point_hook(uintptr_t f, float *out, int id, uintptr_t buf)
{
	float *r = g_point_orig(f, out, id, buf);
	if (t_player && out && (id == 4 || id == 2) && f == me() && GetTickCount64() - g_head_ms.load(std::memory_order_relaxed) < 250)
		for (int c = 0; c < 3; ++c)
			out[c] = g_head[c].load(std::memory_order_relaxed);
	return r;
}
} // namespace lookat
// S8.10 - start distance (author: 4 m "measured between the two fighters' closest points of potential contact", "for
// every round"). The game's placement exe+0x756300(fighter A, fighter B, r8d, r9d) runs at each round's start (after the
// intros: those place the fighters themselves) and puts the two roots 1000 mm either side of the stage's start point.
// Her foremost front foot stands 1.80 m ahead of her root, the player's body about 0.35 m ahead of theirs, so the
// roots go (gap + 1800 + 350) mm apart: after the game's own placement, in her fights only, both are moved out along
// their own line about the same middle (the six position fields the game wrote; facing untouched).
// Author's test of Build 2 (2026-12-12): "I determined that 2500 would be the best value" -> the default. At 4000 and
// 8000 (roots 6150 / 10150 mm apart) the game itself moved a fighter within the round call after the placement, in
// all three rounds of that fight (log: round 1 the player ended 1.6 m from her - "Leo appeared right inside [her]
// front-right leg" -, round 2 both were pulled in, round 3 she stood 1.1 m nearer); at 3000 and 2500 (5150 / 4650 mm)
// both stayed where they were put (what moved them at the larger values was never found; 2500 is safe).
namespace startd {
constexpr int kGap = 2500; // mm between the closest points (the author's value)
constexpr float kHerReach = 1800.0f, kPlayerReach = 350.0f;
using PlaceFn = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, uint32_t, uint32_t);
PlaceFn g_place_orig = nullptr;
uintptr_t __fastcall place_hook(uintptr_t a, uintptr_t b, uint32_t c, uint32_t d)
{
	const uintptr_t r = g_place_orig(a, b, c, d);
	if (!ours() || !a || !b || (a != me() && b != me()))
		return r;
	float pa[3], pb[3];
	if (!t7::safe_copy(pa, a + 0xE0, sizeof pa) || !t7::safe_copy(pb, b + 0xE0, sizeof pb))
		return r;
	const float dx = pb[0] - pa[0], dz = pb[2] - pa[2], len = std::sqrt(dx * dx + dz * dz);
	if (!std::isfinite(len) || len < 100.0f)
	{
		logf("secret start: round placement not widened (roots %.0f mm apart)", len);
		return r;
	}
	const float half = (float(kGap) + kHerReach + kPlayerReach) * 0.5f;
	const float mx = (pa[0] + pb[0]) * 0.5f, mz = (pa[2] + pb[2]) * 0.5f, ux = dx / len, uz = dz / len;
	auto put = [](uintptr_t f, float x, float z) {
		for (const uintptr_t o : { uintptr_t(0xE0), uintptr_t(0xF4), uintptr_t(0x160) })
			*reinterpret_cast<float *>(f + o) = x, *reinterpret_cast<float *>(f + o + 8) = z;
	};
	put(a, mx - ux * half, mz - uz * half), put(b, mx + ux * half, mz + uz * half);
	logf("secret start: round placement (args %u %u, phase %d, round %d) - roots %.0f %.0f / %.0f %.0f (%.0f mm apart) -> %.0f %.0f / %.0f %.0f "
		 "(%.0f mm apart = %d mm between the closest points)", c, d, phase(), t7::read_global(warmup::kRound), pa[0], pa[2], pb[0], pb[2], len,
		mx - ux * half, mz - uz * half, mx + ux * half, mz + uz * half, half * 2, kGap);
	return r;
}
} // namespace startd
void build2_install()
{
	static const uint8_t pp[] = { 0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56, 0x48, 0x8D, 0x68, 0xA1 };
	static const uint8_t pl[] = { 0x40, 0x55, 0x53, 0x41, 0x54, 0x48, 0x8D, 0xAC, 0x24, 0x00, 0xEA, 0xFF, 0xFF };
	static const uint8_t pt[] = { 0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x30 };
	auto hook = [](uintptr_t rva, const uint8_t *pro, size_t n, void *to, void **orig) {
		auto *fn = reinterpret_cast<void *>(t7::exe_base() + rva);
		return coex::cmp(fn, pro, n) == 0 && MH_CreateHook(fn, to, orig) == MH_OK && MH_EnableHook(fn) == MH_OK;
	};
	const bool okp = hook(0x756300, pp, sizeof pp, reinterpret_cast<void *>(&startd::place_hook), reinterpret_cast<void **>(&startd::g_place_orig));
	// the target hook first: the look-at hook only matters with it
	const bool okt = hook(0x731BF0, pt, sizeof pt, reinterpret_cast<void *>(&lookat::point_hook), reinterpret_cast<void **>(&lookat::g_point_orig));
	const bool okl = okt && hook(0x737110, pl, sizeof pl, reinterpret_cast<void *>(&lookat::look_hook), reinterpret_cast<void **>(&lookat::g_look_orig));
	if (!okp || !okt || !okl)
		logf("secret: start / look hooks failed (placement %s, look target %s, look-at %s) - the usual start distance / the player looks beside the machine",
			okp ? "ok" : "FAILED", okt ? "ok" : "FAILED", okl ? "ok" : "FAILED");
}
// ---------------------------------------------------------------- Build 3 (S8.12 / S8.13): her face + name at her lifebar
// The lifebar's picture loader exe+0x4C4A30(hud) runs once when the fight's HUD is made, for both sides: the face ->
// [hud + side * 0x38 + 0xC0], the name picture -> + 0xC8. For the CPU's side in Treasure Battle (cfg mode 11) with
// fight type [cfg + 0xBA8] 1 or 2 it takes both NAMES from the fight settings (face cfg + 0x9A4 + slot * 0x80, name
// picture cfg + 0xAA4 + slot * 0x80; slot 0 = the left lifebar) - the game's own override for the Devil Kazumi special
// match. Her fight is type 0, so for the length of that one call the type reads 1 and the four names are ours
// (secret::hudpic, secret_stage.hpp); everything is put back before the call returns. The player's side never takes
// that path.
// Name picture or username: exe+0x4C5A70(hud) shows a side's username text + rank + title in place of the name
// picture when 0x3D0F50(record) says the side has a username (record = player info + 0x70; its kind [0] is 1 = a
// player, 3 = a ghost). For the length of that call her side's record kind reads 0, so the name picture shows as in
// the special matches. Only for the HUD whose pictures we set.
namespace hudp {
using Fn = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
using Fn1 = bool(__fastcall *)(uintptr_t);
Fn g_pic_orig = nullptr;
std::atomic<uintptr_t> g_hud{ 0 }; // the HUD that shows our pictures
constexpr uintptr_t kCfgType = 0xBA8, kCfgFace = 0x9A4, kCfgName = 0xAA4, kRecKind = 0x70;

uintptr_t __fastcall pic_hook(uintptr_t hud, uintptr_t b, uintptr_t c, uintptr_t d)
{
	g_hud = 0;
	int32_t mode = -1, type = -1;
	uintptr_t cfg = 0;
	if (!secret::g_boss_fight || !secret::model::g_at || !offline_fight() || !secret::hudpic::ready() || !(cfg = gb::battle_cfg()) ||
		!t7::rd(cfg, mode) || mode != 11 || !t7::rd(cfg + kCfgType, type) || type != 0)
	{
		if (secret::g_boss_fight)
			logf("secret: lifebar pictures not set (model %d, pictures %d, cfg mode %d, fight type %d) - the host's own show", int(secret::model::g_at != 0),
				secret::hudpic::g_state.load(), mode, type);
		return g_pic_orig(hud, b, c, d);
	}
	char keep[4][0x80], ours[4][0x80] = {};
	memcpy(keep, reinterpret_cast<void *>(cfg + kCfgFace), sizeof keep); // face 0 / 1, name 0 / 1
	for (int slot = 0; slot < 2; ++slot)
		secret::hudpic::names(slot, ours[slot], ours[2 + slot], 0x80);
	memcpy(reinterpret_cast<void *>(cfg + kCfgFace), ours, sizeof ours);
	*reinterpret_cast<volatile int32_t *>(cfg + kCfgType) = 1;
	const uintptr_t r = g_pic_orig(hud, b, c, d);
	*reinterpret_cast<volatile int32_t *>(cfg + kCfgType) = type;
	memcpy(reinterpret_cast<void *>(cfg + kCfgFace), keep, sizeof keep);
	g_hud = hud;
	return r;
}

// Build 3e (2026-12-13): the lifebar's "username or name picture" question is 0x3D0F50(record) (true = record kind
// 1 / 3 and mode not 5 / 6 / 8 -> username, rank, title). Builds 3-3d changed her record's kind around the HUD calls:
// 0x4C2CA0 is the HUD's endless per-frame task (it loops back from 0x4C38D2 and re-asks at 0x4C2FBA on every refresh)
// and never returns, so the kind stayed 0 - and at the match-deciding K.O. the rank update 0x3D1BC0 met kind 0 and
// crashed on purpose (0x3D1D56: mov [0], ebx; both crash dumps). Now the record is never touched: the question
// itself answers "no" for HER record when the lifebar code (exe 0x4C0000-0x4C7000) asks.
Fn1 g_ask_orig = nullptr;
bool __fastcall ask_hook(uintptr_t rec)
{
	const uintptr_t ret = uintptr_t(_ReturnAddress()) - t7::exe_base();
	if (ret >= 0x4C0000 && ret < 0x4C7000 && rec && secret::hudpic::g_state.load() >= 0 &&
		(secret::g_boss_fight || (secret::g_screen_t0 && !secret::g_screen_preview)) && offline_fight())
		if (const uintptr_t info = gb::player_info(0); info && rec == info + kRecKind)
			return false; // the name picture
	return g_ask_orig(rec);
}
} // namespace hudp

void build3_install()
{
	static const uint8_t pp[] = { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20, 0x55 };
	auto hook = [](uintptr_t rva, const uint8_t *pro, size_t n, void *to, void **orig) {
		auto *fn = reinterpret_cast<void *>(t7::exe_base() + rva);
		return coex::cmp(fn, pro, n) == 0 && MH_CreateHook(fn, to, orig) == MH_OK && MH_EnableHook(fn) == MH_OK;
	};
	static const uint8_t pa[] = { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9 }; // 0x3D0F50: push rbx; sub rsp,20; mov rbx,rcx
	const bool oka = hook(0x3D0F50, pa, sizeof pa, reinterpret_cast<void *>(&hudp::ask_hook), reinterpret_cast<void **>(&hudp::g_ask_orig));
	const bool okp = oka && hook(0x4C4A30, pp, sizeof pp, reinterpret_cast<void *>(&hudp::pic_hook), reinterpret_cast<void **>(&hudp::g_pic_orig));
	if (!oka || !okp)
		logf("secret: lifebar hooks failed (name question %s, pictures %s) - the host's face and the ghost's name show", oka ? "ok" : "FAILED", okp ? "ok" : "FAILED");
}
void neck_apply(uintptr_t mats, const float (*m)[40])
{
	float h[19][40], wld[19][16]; // the left hand's chain (game values), ours for the pieces placed here
	if (!hand_chain(mats, m, 1, h, wld))
		return;
	const uintptr_t at = mats + (22 + 19) * 0xA0;
	const int f = neck_frame();
	bool done = false;
	auto put = [&](int s, const float *W) {
		float ip[16];
		mat_inv_affine(wld[kHandPar[s]], ip); // its parent: the game's (Ring's: Middle) or a piece placed above
		mat_mul(W, ip, h[s]);
		memcpy(h[s] + 16, W, 16 * sizeof(float)), memcpy(wld[s], W, 16 * sizeof(float));
		done |= guarded_write(at + s * 0xA0, h[s], 32 * sizeof(float));
	};
	float tip[16] = {};
	for (int k = 0; k < neckt::kNeckSegs; ++k)
	{
		float E[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }, t[16], W[16];
		if (f > 0)
			for (int r = 0; r < 4; ++r)
				for (int c = 0; c < 3; ++c)
					E[r * 4 + c] = neckt::kNeckTrack[f][k][r * 3 + c];
		if (k == neckt::kNeckSegs - 1) // S8.5: the head's bone - her own head pose, then the tracking turn
		{
			float Q[16], EQ[16], HF[16];
			bool tick = false;
			headtrk::own(Q, &tick);
			mat_mul(E, Q, EQ);
			mat_mul(EQ, m[2] + 16, HF);
			mat_mul(neckt::kNeckRel[k], HF, W);
			headtrk::track(HF, tick, W);
			put(neckt::kNeckSlot[k], W);
			memcpy(tip, W, sizeof W);
			continue;
		}
		mat_mul(neckt::kNeckRel[k], E, t);
		mat_mul(t, m[2] + 16, W);
		put(neckt::kNeckSlot[k], W);
	}
	const NeckVis v = g_neck_vis;
	const float *chest = m[2] + 28;
	auto shrunk = [](float *W, float x, float y, float z) {
		memset(W, 0, 16 * sizeof(float));
		W[0] = W[5] = W[10] = 0.001f, W[12] = x, W[13] = y, W[14] = z, W[15] = 1;
	};
	float R[16], B[16];
	if (v.ring)
	{
		memset(R, 0, sizeof R);
		// Build 3 (the stepped fade): the ring's fainter copies hang under the full one, kRingFadeGap apart in the bone's frame -
		// the bone is raised so that copy `level` lies at the ring's height: the copies not yet shown are far under the
		// floor, the ones already shown far above the arena (outside the fight camera's view)
		R[0] = R[5] = R[10] = v.scale, R[12] = v.p[0], R[13] = v.p[1] + v.scale * float(std::clamp(v.level, 0, neckt::kRingFade - 1)) * neckt::kRingFadeGap,
		R[14] = v.p[2], R[15] = 1;
	}
	else
		shrunk(R, chest[0], chest[1], chest[2]);
	put(neckt::kRingSlot, R);
	float H[3], d[3];
	for (int c = 0; c < 3; ++c)
		H[c] = neckt::kHeadC[0] * tip[c] + neckt::kHeadC[1] * tip[4 + c] + neckt::kHeadC[2] * tip[8 + c] + tip[12 + c], d[c] = H[c] - v.p[c];
	lookat::head_seen(H); // S8.8: where the player looks
	const float dl = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
	const bool beam = v.ring && v.beam && f >= kBeamFrom && f <= kBeamTo && dl > 50.0f && d[1] > 0;
	if (beam) // the tube's near end on her head, its y axis along the beam (the shortest turn from straight up: no twist)
	{
		for (int c = 0; c < 3; ++c)
			d[c] /= dl;
		const float w[3] = { d[2], 0, -d[0] }, k1 = 1.0f / (1.0f + d[1]); // up x d, 1 / (1 + cos)
		auto turn = [&](const float *a, float *o) {
			const float c1[3] = { w[1] * a[2] - w[2] * a[1], w[2] * a[0] - w[0] * a[2], w[0] * a[1] - w[1] * a[0] };
			const float c2[3] = { w[1] * c1[2] - w[2] * c1[1], w[2] * c1[0] - w[0] * c1[2], w[0] * c1[1] - w[1] * c1[0] };
			for (int c = 0; c < 3; ++c)
				o[c] = a[c] + c1[c] + c2[c] * k1;
		};
		const float ex[3] = { 1, 0, 0 }, ez[3] = { 0, 0, 1 };
		memset(B, 0, sizeof B);
		turn(ex, B), turn(ez, B + 8);
		B[4] = d[0], B[5] = d[1], B[6] = d[2], B[12] = H[0], B[13] = H[1], B[14] = H[2], B[15] = 1;
	}
	else if (v.ring)
		shrunk(B, v.p[0], R[13] - 100.0f, v.p[2]); // under the ring bone (the tube's far end rides it)
	else
		shrunk(B, chest[0], chest[1], chest[2]);
	put(neckt::kBeamSlot, B);
	(void)done;
}
// S6 (2026-12-10; the project log "S6 research"): her chest laser, move 165. The beam leaves the chest barrel (part of the
// beam-top module, rigid on the Spine2 slot) along its axis: tools/w6m/s6_chest_build.py -> kChestMouth / kChestAxis
// in the slot's frame, so her own 165 animation aims and sweeps it (the floor ~3 m ahead at move frames 168-190, out
// and up over 190-210). On at move frames kChestOn-kChestOff (the original's 0x80d5 / 0x80d7). It ends where it meets
// the floor (y 0 in the bone buffer's space, as the neck laser's ring) or kChestLen mm out. The look (author: "plain
// white beam for now", glow + effects in S7): a tube whose near end rides right Thumb1 (put on the mouth, y axis along
// the beam) and whose far end rides right Thumb2 (put on the end); not shown = both shrunk into her chest (as the
// neck's beam). Every build also leaves the mouth / axis / end for proj::chest_tick (the hit).
namespace chestt {
#include "secret_boss_chest.inc"
}
constexpr int kChestOn = 168, kChestOff = 225;
constexpr float kChestLen = 12000.0f;
std::atomic<int> g_chest_floor{ -1 };               // where the beam meets the floor, mm from her (-1 = it does not; for the log)
struct ChestBeam { bool ok, on; float p[3], d[3], e[3]; int mv, fr; }; // the last build's mouth, axis, end (game thread)
ChestBeam g_chest = {};
// S6 fix (author 2026-12-10, after the diagnosis: her animation turns the beam 20-23 deg to the barrel's side, so it
// passed 1.5-2.8 m beside a player standing still): at move frame kChestLock proj::chest_tick locks a target = the
// player's spot on the floor plane then; from there on the beam's sideways direction runs from the mouth to that spot
// (her animation keeps the pitch: the sweep from the floor out and up). A sidestep after the lock leaves the line.
// The drawn beam and the hit use the same line. g_chest_late = the beam of the late pass (the fighter update: the
// last build before Unreal reads = what is drawn) - the hit test uses it (the passes of one frame differ ~260 mm).
constexpr int kChestLock = 155;
struct ChestLock { bool on; float t[2]; };
ChestLock g_chest_lock = {};
ChestBeam g_chest_late = {};
bool chest_window(int mv, int fr) { return mv == 165 && fr >= kChestOn && fr <= kChestOff && rules::hers_now(); }
// S8.6 (2026-12-12; the project log "S8.6 research", author: "pursue a building of both A and B"): the beam top. Our model held
// it in a modelling pose that is no frame of its own track (the barrel at its END position, 0.32 m out of her chest;
// the hood 0.28 m up, over her head). Now the hood and the barrel ride the free LEFT-hand Thumb1 / Thumb2 (m3_build.py
// REBIND) and follow the beam top's baked track (ADDITIONAL 3 5.3: hood up 378 / forward 185 over 1-101, barrel spins
// and slides out over 1-150; tools/w6m/s86_beam_build.py): piece world = kBtRel x track(frame) x the Spine2 slot's world.
// At rest = frame 0 (hood down, barrel in). In 165 the track starts at move frame kBtStart, so the barrel is fully
// out (frame 150 = where it always was: the beam's mouth unchanged) when the beam comes on at 168 (the original's start
// is unknown: ours); held until the beam goes off (225), then back kBtBack frames a game frame (also when 165 is cut
// short). The chest beam's mouth + axis move with the barrel (chest_apply). The rear tubes stay on the chest (frame 0).
namespace btt {
#include "secret_boss_beamtop.inc"
}
constexpr int kBtStart = 18; // 165's move frame at which the track starts (author-tested S8.6)
constexpr int kBtBack = 2;            // track frames a game frame on the way back
int g_bt_f = 0;                       // this build's track frame (beamtop_apply -> chest_apply; game thread)
bool g_bt_fresh = true;               // a new fight / her model just put on: at rest
int beamtop_frame()
{
	static int shown = 0, last_key = INT_MIN;
	if (g_bt_fresh)
		shown = 0, last_key = INT_MIN, g_bt_fresh = false;
	const int mv = cur_id();
	int tf = 0;
	t7::rd(me() + 0x1D4, tf);
	const int key = mv * 4096 + (tf & 4095);
	if (key == last_key) // the same game frame (the builder, the stage pass and the late pass all build)
		return shown;
	last_key = key;
	const int prev = shown;
	if (mv == 165 && rules::hers_now() && tf <= kChestOff)
		shown = std::max(std::clamp(tf - kBtStart, 0, btt::kBtFrames - 1), shown - kBtBack);
	else
		shown = std::max(0, shown - kBtBack);
	if (prev == 0 && shown > 0)
		logf("secret beam top: opens (move %d frame %d)", mv, tf);
	if (prev < btt::kBtFrames - 1 && shown == btt::kBtFrames - 1)
		logf("secret beam top: fully out (move %d frame %d)", mv, tf);
	if (prev > 0 && shown == 0)
		logf("secret beam top: back at rest (move %d frame %d)", mv, tf);
	return shown;
}
// a piece's motion at track frame f (rows convention); identity = the old modelling pose
void bt_E(int f, int k, float *E)
{
	static const float I[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
	memcpy(E, I, sizeof I);
	if (f < 0 || f >= btt::kBtFrames)
		return;
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c < 3; ++c)
			E[r * 4 + c] = btt::kBtTrack[f][k][r * 3 + c];
}
void beamtop_apply(uintptr_t mats, const float (*m)[40])
{
	float h[19][40], wld[19][16]; // the left hand's chain (game values), ours for the pieces placed here
	if (!hand_chain(mats, m, 1, h, wld))
		return;
	const uintptr_t at = mats + (22 + 19) * 0xA0;
	g_bt_f = beamtop_frame();
	bool done = false;
	for (int k = 0; k < btt::kBtPieces; ++k) // the hood (Thumb1) before the barrel (Thumb2, its child)
	{
		const int s = btt::kBtSlot[k];
		float E[16], t[16], W[16], ip[16];
		bt_E(g_bt_f, k, E);
		mat_mul(btt::kBtRel[k], E, t);
		mat_mul(t, m[2] + 16, W);
		mat_inv_affine(wld[kHandPar[s]], ip);
		mat_mul(W, ip, h[s]);
		memcpy(h[s] + 16, W, sizeof W), memcpy(wld[s], W, sizeof W);
		done |= guarded_write(at + s * 0xA0, h[s], 32 * sizeof(float));
	}
	(void)done;
}
void chest_apply(uintptr_t mats, const float (*m)[40])
{
	float h[19][40], wld[19][16]; // after pod_apply: the right hand's chain holds the pod pieces
	if (!hand_chain(mats, m, 0, h, wld))
		return;
	const uintptr_t at = mats + 22 * 0xA0;
	const float *S = m[2] + 16;
	ChestBeam c = {};
	float Eb[16], mp[3], ma[3]; // S8.6: the mouth + axis carried by the barrel's motion (the track frame of this build)
	bt_E(g_bt_f, btt::kBtBarrel, Eb);
	for (int k = 0; k < 3; ++k)
		mp[k] = chestt::kChestMouth[0] * Eb[k] + chestt::kChestMouth[1] * Eb[4 + k] + chestt::kChestMouth[2] * Eb[8 + k] + Eb[12 + k],
		ma[k] = chestt::kChestAxis[0] * Eb[k] + chestt::kChestAxis[1] * Eb[4 + k] + chestt::kChestAxis[2] * Eb[8 + k];
	for (int k = 0; k < 3; ++k)
		c.p[k] = mp[0] * S[k] + mp[1] * S[4 + k] + mp[2] * S[8 + k] + S[12 + k],
		c.d[k] = ma[0] * S[k] + ma[1] * S[4 + k] + ma[2] * S[8 + k];
	const float dn = std::sqrt(c.d[0] * c.d[0] + c.d[1] * c.d[1] + c.d[2] * c.d[2]);
	if (!(dn > 1e-3f) || !std::isfinite(c.p[0] + c.p[1] + c.p[2]))
		return;
	for (float &x : c.d)
		x /= dn;
	c.mv = cur_id();
	if (g_chest_lock.on && c.mv == 165) // the sideways direction onto the locked spot, the pitch kept
	{
		const float tx = g_chest_lock.t[0] - c.p[0], tz = g_chest_lock.t[1] - c.p[2], tl = std::sqrt(tx * tx + tz * tz),
					h = std::sqrt(c.d[0] * c.d[0] + c.d[2] * c.d[2]);
		if (tl > 300.0f)
			c.d[0] = tx / tl * h, c.d[2] = tz / tl * h;
	}
	float len = kChestLen;
	if (c.d[1] < -1e-3f && c.p[1] > 0)
		len = std::min(len, -c.p[1] / c.d[1]);
	for (int k = 0; k < 3; ++k)
		c.e[k] = c.p[k] + c.d[k] * len;
	c.ok = true;
	t7::rd(me() + 0x1D4, c.fr);
	c.on = chest_window(c.mv, c.fr);
	{
		const float bx = c.e[0] - m[0][28], bz = c.e[2] - m[0][30];
		g_chest_floor = len < kChestLen ? int(std::sqrt(bx * bx + bz * bz)) : -1;
	}
	g_chest = c;
	if (g_in_late)
		g_chest_late = c;
	bool done = false;
	auto put = [&](int s, const float *W) {
		float ip[16];
		mat_inv_affine(wld[kHandPar[s]], ip);
		mat_mul(W, ip, h[s]);
		memcpy(h[s] + 16, W, 16 * sizeof(float)), memcpy(wld[s], W, 16 * sizeof(float));
		done |= guarded_write(at + s * 0xA0, h[s], 32 * sizeof(float));
	};
	float N[16] = {}, F[16] = {};
	if (c.on) // near end on the mouth, y along the beam (the shortest turn from straight up: no twist); far end the same at e
	{
		const float *d = c.d;
		const float w[3] = { d[2], 0, -d[0] }, k1 = 1.0f / std::max(1e-4f, 1.0f + d[1]);
		auto turn = [&](const float *a, float *o) {
			const float c1[3] = { w[1] * a[2] - w[2] * a[1], w[2] * a[0] - w[0] * a[2], w[0] * a[1] - w[1] * a[0] };
			const float c2[3] = { w[1] * c1[2] - w[2] * c1[1], w[2] * c1[0] - w[0] * c1[2], w[0] * c1[1] - w[1] * c1[0] };
			for (int k = 0; k < 3; ++k)
				o[k] = a[k] + c1[k] + c2[k] * k1;
		};
		const float ex[3] = { 1, 0, 0 }, ez[3] = { 0, 0, 1 };
		if (d[1] > -0.999f)
			turn(ex, N), turn(ez, N + 8);
		else // straight down: a half turn about x
			N[0] = 1, N[10] = -1;
		N[4] = d[0], N[5] = d[1], N[6] = d[2], N[15] = 1;
		memcpy(F, N, sizeof F);
		for (int k = 0; k < 3; ++k)
			N[12 + k] = c.p[k], F[12 + k] = c.e[k];
	}
	else
	{
		const float *chest = m[2] + 28;
		N[0] = N[5] = N[10] = 0.001f, N[12] = chest[0], N[13] = chest[1], N[14] = chest[2], N[15] = 1;
		memcpy(F, N, sizeof F);
	}
	put(chestt::kChestNear, N);
	put(chestt::kChestFar, F);
	(void)done;
}
void shells_apply(uintptr_t mats, const float (*m)[40])
{
	float h[2][19][40], wld[2][19][16]; // after pod_apply: the right hand's chain holds the pod pieces
	bool ok[2];
	for (int hd = 0; hd < 2; ++hd)
		ok[hd] = hand_chain(mats, m, hd, h[hd], wld[hd]);
	const float sc = 1.0f; // shell size = the original (author-tested)
	uint32_t shown = 0;
	for (int i = 0; i < podt::kShells; ++i)
	{
		const int hd = podt::kShellHand[i], s = podt::kShellSlot[i];
		if (!ok[hd])
			continue;
		const float *pw = wld[hd][kHandPar[s]];
		float W[16] = {}, ip[16];
		const ShellVis &v = g_shell_vis[i];
		if (v.on) // the mesh's -y (its nose) along d, the nose tip on p
		{
			float y[3] = { -v.d[0], -v.d[1], -v.d[2] }, x[3], z[3];
			const float ref[3] = { 0, 0, std::fabs(y[2]) < 0.9f ? 1.0f : 0.0f }, ref2[3] = { 1, 0, 0 };
			const float *rf = ref[2] != 0 ? ref : ref2;
			x[0] = y[1] * rf[2] - y[2] * rf[1], x[1] = y[2] * rf[0] - y[0] * rf[2], x[2] = y[0] * rf[1] - y[1] * rf[0];
			const float xn = std::sqrt(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
			for (int c = 0; c < 3; ++c)
				x[c] /= xn;
			z[0] = x[1] * y[2] - x[2] * y[1], z[1] = x[2] * y[0] - x[0] * y[2], z[2] = x[0] * y[1] - x[1] * y[0];
			for (int c = 0; c < 3; ++c)
				W[c] = x[c] * sc, W[4 + c] = y[c] * sc, W[8 + c] = z[c] * sc, W[12 + c] = v.p[c] + y[c] * podt::kShellHalf * sc;
			W[15] = 1;
			++shown;
		}
		else // S4.3c: parked LOADED in a pod tube, full size and rigid (the shrunk copies set the game's move-end cross-fade
		     // off - her idle "rolled to her left": twist tests 1 + 2, the project log 2026-12-09): nose kShellPark mm inside the
		     // tube's mouth, pointing out; follows the tube as the pod opens. No pod pose yet: at her chest bone.
		{
			const int tb = i % 3;
			if (g_tube_ok)
			{
				const float *d = g_tube_d[tb], *tw = g_tube_W[tb];
				float y[3] = { -d[0], -d[1], -d[2] }, x[3], z[3];
				const float *rf = tw; // the tube's own x axis as the reference across (it turns with the tube)
				x[0] = y[1] * rf[2] - y[2] * rf[1], x[1] = y[2] * rf[0] - y[0] * rf[2], x[2] = y[0] * rf[1] - y[1] * rf[0];
				float xn = std::sqrt(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
				if (xn < 1e-3f)
					x[0] = y[1], x[1] = -y[0], x[2] = 0, xn = std::sqrt(x[0] * x[0] + x[1] * x[1]) + 1e-12f;
				for (int c = 0; c < 3; ++c)
					x[c] /= xn;
				z[0] = x[1] * y[2] - x[2] * y[1], z[1] = x[2] * y[0] - x[0] * y[2], z[2] = x[0] * y[1] - x[1] * y[0];
				for (int c = 0; c < 3; ++c) // nose tip at the mouth minus kShellPark along the axis; centre a half length further in
					W[c] = x[c], W[4 + c] = y[c], W[8 + c] = z[c],
					W[12 + c] = g_tube_p[tb][c] - d[c] * kShellPark + y[c] * podt::kShellHalf;
				W[15] = 1;
			}
			else
				memcpy(W, m[2] + 16, sizeof W);
		}
		mat_inv_affine(pw, ip);
		mat_mul(W, ip, h[hd][s]);
		memcpy(h[hd][s] + 16, W, sizeof W);
		guarded_write(mats + (22 + 19 * hd + s) * 0xA0, h[hd][s], 32 * sizeof(float));
	}
	(void)shown;
}
void mats_post(int idx, uintptr_t mats) // warmup.hpp's builder / stage hooks (game thread)
{
	if (secret::g_boss_fight && g_side >= 0 && idx != g_side)
		headtrk::player_seen(mats); // S8.5: where the player's head is (her head tracking)
	if (!secret::g_boss_fight || !secret::model::g_at || idx != g_side || !ours())
	{
		if (idx == g_side)
			g_have = false, headtrk::g_fresh = true, g_bt_fresh = true;
		return;
	}
	float m[22][40]; // 22 slots (20 / 21 = the toes)
	if (!t7::safe_copy(m, mats, sizeof m))
		return;
	// M4b (author's test 2026-12-07: upper body judders at every change of animation): this must work from the game's
	// own values every time - it runs twice in some frames (builder + stage hooks), and the game may read the buffer
	// back. A slot still holding what we wrote gets the game's value back (here, and in mats_pre before the builder);
	// a slot the game rewrote in between keeps the game's new value.
	if (g_have && g_last == mats)
		for (int s = 0; s < 22; ++s)
			if (std::memcmp(m[s], g_ours[s], 16 * sizeof(float)) == 0) // M4h: by the LOCAL half (the stage redoes worlds)
				memcpy(m[s], g_game[s], 16 * sizeof(float)); // (our pass rebuilds every world from the locals)
	memcpy(g_game, m, sizeof m);
	// (a root lift by her height factor was tried in M3d-f: no visible effect - Unreal's pose is root-relative; removed)
	const float raise = float(kRaiseMm);
	for (int s = 1; s < 20; ++s)
	{
		float *L = m[s], *W = m[s] + 16;
		const float *PW = m[kLenParent[s]] + 16;
		L[12] = len::kData[1 + s * 3], L[13] = len::kData[2 + s * 3], L[14] = len::kData[3 + s * 3];
		if (kLenParent[s] == 0 && raise != 0) // Spine1 / Hip: world up (0, raise, 0) in the root's frame = raise x the root's rotation column 1
			for (int k = 0; k < 3; ++k)
				L[12 + k] += raise * PW[k * 4 + 1];
		for (int r = 0; r < 4; ++r)
			for (int c = 0; c < 4; ++c)
				W[r * 4 + c] = L[r * 4] * PW[c] + L[r * 4 + 1] * PW[4 + c] + L[r * 4 + 2] * PW[8 + c] + L[r * 4 + 3] * PW[12 + c];
	}
	for (int s = 20; s < 22; ++s) // the toes follow their (lengthened) feet
	{
		mat_mul(m[s], m[kLenParent[s]] + 16, m[s] + 16);
	}
	body_apply(m);
	anchors_apply(m);
	memcpy(g_ours, m, sizeof m), g_last = mats, g_have = true;
	guarded_write(mats, m, sizeof m);
	fists_apply(mats, m); // S2.4: her fists on their finger bones
	pod_apply(mats, m);    // S4.4: her missile pod's pieces (right-hand finger bones)
	beamtop_apply(mats, m); // S8.6: the beam top's hood + barrel (left Thumb1 / Thumb2; before chest_apply + shells_apply)
	neck_apply(mats, m);   // S5b: her neck + head, the laser's beam and floor ring (left-hand finger bones)
	chest_apply(mats, m);  // S6: the chest laser's beam (right Thumb1 / Thumb2)
	shells_apply(mats, m); // S4.3: the falling cannon shells (finger leaves)
}

// S1b (2026-12-10; the project log "S1b research"): her hurt areas. T7 keeps 14 vertical cylinders per fighter at +0xF10
// (0x20 each: centre x y z w in the bone buffer's stage space, +0x10 half-height, +0x14 radius^2, +0x18 radius) on the
// original's 14 bones (exe table 0x28BD160). Every fight frame exe+0x726780 sets each fighter's sizes from a table
// SHARED by every fighter of that character (never patched: a Jack-7 player would grow too); the attack / projectile
// tests read +0xF10 after it. So right after it, for her fighter only (boss fight, her book, her model worn - the
// same conditions as her bone lengths): the original's 14 radii (half-height = radius, as T7's own), and
// the three centres her carrier slots displace: the waist on Spine1 (T7: root + 60, ~70 cm low - her body is raised),
// the neck at Spine2 x her neck offset (slot 4 carries a front leg), the wrists at the elbow x her forearm (slots 9 /
// 13 carry front legs; they stay after a fist is fired, as in the original). The other 10 = T7's, on our skeleton.
namespace hurt {
constexpr float kRadius[14] = { 550, 550, 550, 550, 780, 780, 550, 550, 550, 660, 660, 1980, 1320, 1320 };
using SizeFn = void(__fastcall *)(uintptr_t fighter);
SizeFn g_orig = nullptr;
bool g_logged = false;
// a slot's position from its local offset (her length table) and the parent slot's world (rows convention)
void place(const float (*m)[40], int slot, int parent, float *out)
{
	const float *t = len::kData + 1 + slot * 3, *W = m[parent] + 16;
	for (int c = 0; c < 3; ++c)
		out[c] = t[0] * W[c] + t[1] * W[4 + c] + t[2] * W[8 + c] + W[12 + c];
}
void apply(uintptr_t f)
{
	if (!secret::g_boss_fight)
		g_logged = false; // once per fight (the step runs for both fighters every frame)
	if (!secret::g_boss_fight || !secret::model::g_at || g_side < 0 || f != me() || !ours())
		return;
	const uintptr_t mats = warmup::g_main_mats[g_side & 1];
	float m[14][40];
	if (!mats || !t7::safe_copy(m, mats, sizeof m))
		return;
	float rec[14][8];
	if (!t7::safe_copy(rec, f + 0xF10, sizeof rec))
		return;
	for (int i = 0; i < 14; ++i) // the original's radii (author-tested S1b)
	{
		const float r = kRadius[i];
		rec[i][4] = r, rec[i][5] = r * r, rec[i][6] = r;
	}
	for (int c = 0; c < 3; ++c)
		rec[11][c] = m[1][16 + 12 + c]; // waist: Spine1
	place(m, 4, 2, rec[8]);   // neck
	place(m, 9, 8, rec[3]);   // right wrist
	place(m, 13, 12, rec[2]); // left wrist
	if (guarded_write(f + 0xF10, rec, sizeof rec) && !g_logged)
		g_logged = true, logf("secret hurt: her 14 hurt areas set (waist / neck / wrists placed on her body)");
}
void __fastcall size_hook(uintptr_t fighter)
{
	g_orig(fighter);
	apply(fighter);
}
}
void hurt_install()
{
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x83, 0xEC, 0x20 }; // mov [rsp+10], rbx; push rsi; sub rsp, 20
	auto *fn = reinterpret_cast<void *>(t7::exe_base() + 0x726780);
	const bool ok = coex::cmp(fn, pro, sizeof pro) == 0 &&
		MH_CreateHook(fn, reinterpret_cast<void *>(&hurt::size_hook), reinterpret_cast<void **>(&hurt::g_orig)) == MH_OK && MH_EnableHook(fn) == MH_OK;
	if (!ok)
		logf("secret: hurt-area hook failed (she keeps the stand-in's hurt areas)");
}


// ---------------------------------------------------------------- S2.3: her hits as the game's own projectiles
// T7's projectile system (the project log "S2.3 research"): property 0x820C = spawn limb (+ offsets reset), 0x820D / 0x820E /
// 0x820F = forward / up / side offsets, 0x820B = spawn row N of the projectile table of the moveset the fighter PLAYS
// FROM (+0x1528): MovesetInfo +0x180 rows (0xA8 bytes), +0x188 count. N >= count makes the game write to address 0
// (its own deliberate crash), so spawn() checks the set and the count first. A row's +0x60 = its hit condition list:
// the hit then goes through the game's normal pipeline (block, counter, damage, K.O., walls; the reaction from HER
// file). Her converted file has no rows: install() gives her copy its own (our memory, never freed, like the file).
// ---------------------------------------------------------------- S7d (2026-12-11): her weapons' effects
// The game's own common effects through its own request (exe 0x73F840(id, pos[4], rot), as her dust 0x800B does; the project log
// "S7c lab build"). Picked by the game's effect properties that spawn them (exe table 0x71FA20; names from the public
// TKMovesets property list): 0x804C "Fire explosion" -> effect 0x13, 0x8042 "Smoke" -> 0xB, 0x8063 "Small spark" ->
// 0x12. Impacts (rockets, shells) = explosion + smoke at the impact point; the guns (133-137, 138 / 139) = a spark at
// the muzzle every few fire frames and smoke at the muzzle when a barrage ends.
enum { kWfxBurst, kWfxFlash, kWfxSmoke, kWfxKinds };
constexpr int kWfxId[kWfxKinds] = { 0x13, 0x12, 0xB };
constexpr int kWfxEvery = 3; // muzzle flash: every N fire frames
// S7d v2 (author 2026-12-11: the spark looked wrong - the shotgun item's flash instead): her character item carries the
// game's shotgun muzzle flash per gun (tools/w6m/s7_flash.py: AbilityID 88, ItemEffects rows on R_ / L_ForeArm_Socket at
// the muzzle, its +Y along the barrel); the game plays row n through its own item effect request exe 0x73FB00(side,
// ability id, row) = property 0x8049's (value = id << 8 | row). Rows 1 + gun + 2 x variant (gun 0 right, 1 left;
// variant = the flash 0 / 10 / 20 cm beyond the muzzle; variant 0 author-tested).
constexpr int kFlashAbility = 88, kFlashVariant = 0;
// which gun a point is at: the nearer forearm (her matrix slots 8 right / 12 left); -1 = no matrices
int gun_at(const float *P)
{
	const int s = g_side;
	float m[13][40];
	if (s < 0 || s > 1 || !warmup::g_main_mats[s] || !t7::safe_copy(m, warmup::g_main_mats[s], sizeof m))
		return -1;
	float d[2] = {};
	for (int g = 0; g < 2; ++g)
		for (int k = 0; k < 3; ++k)
			d[g] += (m[g ? 12 : 8][28 + k] - P[k]) * (m[g ? 12 : 8][28 + k] - P[k]);
	return d[1] < d[0] ? 1 : 0;
}
void wfx(int kind, const float *P, const char *what, int gun = -1)
{
	const uintptr_t f = me();
	(void)what;
	if (!f || !secret::g_boss_fight || !offline_fight())
		return;
	if (kind == kWfxFlash)
	{
		const int s = g_side;
		if (gun < 0)
			gun = gun_at(P);
		if (gun < 0 || s < 0 || s > 1)
			return;
		reinterpret_cast<void (*)(int, int, int)>(t7::exe_base() + 0x73FB00)(s, kFlashAbility, 1 + gun + 2 * kFlashVariant);
		return;
	}
	alignas(16) float Q[4] = { P[0], P[1], P[2], 1.0f }, R[4] = {};
	t7::safe_copy(R, f + 0x1390, sizeof R);
	reinterpret_cast<void (*)(int, const float *, const float *)>(t7::exe_base() + 0x73F840)(kWfxId[kind], Q, R);
}
void impact(const float *P, const char *what) { wfx(kWfxBurst, P, what), wfx(kWfxSmoke, P, what); }

namespace proj
{
enum { kRowTest, kRowRocketR, kRowRocketL, kRowGatling, kRowSpin0, kRowShell = kRowSpin0 + 4, kRowNeck, kRows }; // kRowSpin0..+3: 138's hits
// S3b (2026-12-09): her hand rockets as the game's own projectiles. The game places a projectile at its owner's position
// (limb < 0: owner +0x160) or a bone's (+0x70 of the bone buffer slot), plus the forward / up / side offsets (0x820D /
// E / F) turned by her facing, and moves it by the row's speeds each frame (exe+0x757760: velocity = facing x (0,
// row +0x20 up, row +0x1C forward); row +0x28 = lifetime). ADDITIONAL 3 paths (types 56 / 57, identical starts in all 11
// uses; left 153 then flies straight, angled in - see kInward): left 153 starts 2268 ahead / 446 up / 882 to the side and flies 150 mm a
// frame ahead, 1.9 down, 59 frames; right 154 starts 2764 ahead / 2362 up / 98 to the other side and drops 148 a frame,
// 19 frames (built in 1600 ahead of her body point: the author's pick 2026-12-09, under where her fist aims). The left one 1.5x faster
// (author 2026-12-09): 225 mm a frame, 39 frames = the same 8.8 m. 36 damage (her 30 x 1.2), unblockable (decision 7), ends on its first hit; a sidestep clears it.
struct Rocket { int row, fwd, up, side, vfwd, vup, life, move; };
constexpr Rocket kRocket[2] = { { kRowRocketR, 1600, 2362, -98, 0, -148, 19, 154 }, { kRowRocketL, 2268, 446, 882, 225, -3, 39, 153 } };
// the 0x820F side offset runs opposite to ADDITIONAL 3's "right" (S3b test 2, 2026-12-09: both left rockets from her own
// move 153 started on the fist's side with -1); the left rocket flies kInward deg in towards her centre line (all 5
// recorded uses: a straight flight, 11 - 20 deg inwards in her frame at launch, no homing)
constexpr int kSideSign = -1;


constexpr float kInward = 14.0f;
uint32_t *g_rows = nullptr;            // her projectile rows (42 x u32 each)
int g_watch = 0, g_hp0 = 0;            // frames left to watch the player after a spawn, the player's health then
int g_last_slot = -1;                  // the slot the last spawn got

uint32_t g_spin_lvl = 0;               // S3.8: her move 138's hit level (0x806), also on the barrage's hit rows
bool g_spin_rows = false;              // ... the rows are in place
bool g_shell_row = false;              // S4: the cannon shells' hit row is in place
bool g_neck_row = false;               // S5a: the neck laser's hit row is in place

// once per parsed file (both builds; nothing spawns unless asked)
void install(tkm::Set &s)
{
	if (!s.G || g_rows)
		return;
	auto *mem = static_cast<uint8_t *>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
	if (!mem)
		return void(logf("secret proj: out of memory - no projectiles"));
	auto q = [](uint64_t a) -> uint64_t & { return *reinterpret_cast<uint64_t *>(a); };
	const uint64_t rows = uint64_t(mem), cancel = rows + kRows * tkm::kSize[tkm::kProj];
	// the projectile's cancel list: one end-of-list entry (as the game's own rows have: 0x8000, requirement row 0
	// = always, extradata row 0, frames 1..32767, move 0, option 0x50)
	uint32_t *c = reinterpret_cast<uint32_t *>(cancel);
	c[0] = 0x8000, c[1] = 0;
	q(cancel + 8) = s.at[tkm::kReq], q(cancel + 16) = s.at[tkm::kCancelX];
	c[6] = 1, c[7] = 32767, c[8] = 1;
	reinterpret_cast<uint16_t *>(cancel)[18] = 0, reinterpret_cast<uint16_t *>(cancel)[19] = 0x50;
	// the test row = the game's shuriken row (T7_Gigas.tkmvst row 1: straight, 40 frames) with HER fist's hit condition
	// list (move 133: 30 damage, her reaction lists); hit level 0x217 (mid, blockable) / 0x707 (unblockable class)
	static const uint32_t shuriken[42] = { 0x1F, 0, 0, 0, 0, 0, 0, 0xA0, 0, 1, 0x28, 1, 0x64, 0xFA, 0x217, 0, 0, 0, 0, 0, 0, 0x7000010, 0, 0,
		0, 0, 0, 0, 0, 1, 0xC8, 0xFA, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	uint32_t *r = reinterpret_cast<uint32_t *>(rows + kRowTest * tkm::kSize[tkm::kProj]);
	memcpy(r, shuriken, sizeof shuriken);
	uint64_t hc = 0;
	if (s.cnt[tkm::kMove] > 133)
		hc = q(s.at[tkm::kMove] + 133 * tkm::kSize[tkm::kMove] + 0x60);
	q(uint64_t(r) + 0x60) = hc, q(uint64_t(r) + 0x68) = cancel;
	for (int sd = 0; sd < 2; ++sd) // the rockets: the same row with their own speeds, lifetime, unblockable, her move's hit
	{
		const Rocket &k = kRocket[sd];
		uint32_t *rr = reinterpret_cast<uint32_t *>(rows + k.row * tkm::kSize[tkm::kProj]);
		memcpy(rr, shuriken, sizeof shuriken);
		rr[7] = uint32_t(k.vfwd), rr[8] = uint32_t(k.vup), rr[10] = uint32_t(k.life), rr[14] = 0x707;
		uint64_t h = 0;
		uint32_t dmg = 0;
		if (s.cnt[tkm::kMove] > uint64_t(k.move))
			h = q(s.at[tkm::kMove] + k.move * tkm::kSize[tkm::kMove] + 0x60);
		if (h)
			dmg = *reinterpret_cast<uint32_t *>(h + 8);
		logf("secret proj: rocket %s - move %d's hit list %s (damage %u)%s", sd == 0 ? "right" : "left", k.move, h ? "found" : "none", dmg,
			h && dmg ? "" : " - using move 133's");
		q(uint64_t(rr) + 0x60) = h && dmg ? h : hc, q(uint64_t(rr) + 0x68) = cancel;
	}
	{ // S3.7: the gatling's hit - placed on the player where the beam touches; still, 6 frames, unblockable, move 133's hit
		uint32_t *rg = reinterpret_cast<uint32_t *>(rows + kRowGatling * tkm::kSize[tkm::kProj]);
		memcpy(rg, shuriken, sizeof shuriken);
		rg[7] = 0, rg[8] = 0, rg[10] = 6, rg[14] = 0x707;
		q(uint64_t(rg) + 0x60) = hc, q(uint64_t(rg) + 0x68) = cancel;
	}
	// S3.8: the both-arms barrage's hits - 4 rows (two arms can hit 2 frames apart), still, 6 frames, with move 138's
	// own hit list (her 53 / 136) and ITS hit level 0x806: T7's own item handguns use it - unblockable, and its stance
	// bits (& 7 = 6: standing / airborne) let a crouching player duck it, as the original (author 2026-12-09: "the
	// intended strategy to avoid the two-arm barrage beams is to crouch"). Her move 138 keeps it too (S3.8a had 0x707).
	if (s.cnt[tkm::kMove] > 138)
	{
		const uint64_t mv = s.at[tkm::kMove] + 138 * tkm::kSize[tkm::kMove];
		const uint64_t h = q(mv + 0x60);
		g_spin_lvl = *reinterpret_cast<const uint32_t *>(mv + 0x1C);
		logf("secret proj: barrage 138 - hit level %X, hit list %s (damage %u / %u)", g_spin_lvl, h ? "found" : "none", h ? *reinterpret_cast<uint32_t *>(h + 8) : 0,
			h ? *reinterpret_cast<uint32_t *>(h + 0x20) : 0);
		for (int i = 0; h && i < 4; ++i)
		{
			uint32_t *rs = reinterpret_cast<uint32_t *>(rows + (kRowSpin0 + i) * tkm::kSize[tkm::kProj]);
			memcpy(rs, shuriken, sizeof shuriken);
			rs[7] = 0, rs[8] = 0, rs[10] = 6, rs[14] = g_spin_lvl;
			q(uint64_t(rs) + 0x60) = h, q(uint64_t(rs) + 0x68) = cancel;
		}
		g_spin_rows = h != 0;
		// S4 (2026-12-09): the cannon shells' hit (her 146 has none - the original's type-55 projectile carried it):
		// still, 6 frames, 0x707 (unblockable, crouching too), one hit-list entry (the "always" condition of 138's
		// second entry), damage 15 (set exactly on the hit anyway), its own reaction entry = a copy of 138's with every
		// hit direction -> her 237 (the recorded reaction; 237 goes on to her 7 by itself)
		if (h)
		{
			uint8_t *hl = mem + 0x800, *re = mem + 0x840;
			const uint64_t r0 = *reinterpret_cast<const uint64_t *>(h + 0x18 + 0x10);
			memcpy(hl, reinterpret_cast<const void *>(h + 0x18), 0x18);
			*reinterpret_cast<uint32_t *>(hl + 8) = 15;
			if (r0)
			{
				memcpy(re, reinterpret_cast<const void *>(r0), 0x70);
				for (int o = 0x50; o <= 0x62; o += 2) // default, crouch, counter hit x2, left x2, right x2, back x2
					*reinterpret_cast<uint16_t *>(re + o) = 237;
				*reinterpret_cast<uint64_t *>(hl + 0x10) = uint64_t(re);
			}
			uint32_t *rs = reinterpret_cast<uint32_t *>(rows + kRowShell * tkm::kSize[tkm::kProj]);
			memcpy(rs, shuriken, sizeof shuriken);
			rs[7] = 0, rs[8] = 0, rs[10] = 6, rs[14] = 0x707;
			q(uint64_t(rs) + 0x60) = uint64_t(hl), q(uint64_t(rs) + 0x68) = cancel;
			g_shell_row = r0 != 0;
			logf("secret proj: cannon shell row %s (reaction 237)", r0 ? "ready" : "MISSING - no reaction entry");
			// S5a (2026-12-10): the neck laser's hit - the same as the shells' (still, 6 frames, 0x707, damage set exactly
			// on the hit) with every hit direction -> her 167 (her big launch; decision 5 / S5.4)
			uint8_t *nl = mem + 0x8C0, *nr = mem + 0x900;
			memcpy(nl, reinterpret_cast<const void *>(h + 0x18), 0x18);
			*reinterpret_cast<uint32_t *>(nl + 8) = 15;
			if (r0)
			{
				memcpy(nr, reinterpret_cast<const void *>(r0), 0x70);
				for (int o = 0x50; o <= 0x62; o += 2)
					*reinterpret_cast<uint16_t *>(nr + o) = 167;
				*reinterpret_cast<uint64_t *>(nl + 0x10) = uint64_t(nr);
			}
			uint32_t *rn = reinterpret_cast<uint32_t *>(rows + kRowNeck * tkm::kSize[tkm::kProj]);
			memcpy(rn, shuriken, sizeof shuriken);
			rn[7] = 0, rn[8] = 0, rn[10] = 6, rn[14] = 0x707;
			q(uint64_t(rn) + 0x60) = uint64_t(nl), q(uint64_t(rn) + 0x68) = cancel;
			g_neck_row = r0 != 0;
			logf("secret proj: neck laser row %s (reaction 167)", r0 ? "ready" : "MISSING - no reaction entry");
		}
	}
	q(s.G + 0x180) = s.at[tkm::kProj] = rows;
	q(s.G + 0x188) = s.cnt[tkm::kProj] = kRows;
	g_rows = reinterpret_cast<uint32_t *>(rows);
	logf("secret proj: %d projectile row(s) in her moveset (hit conditions %s)", int(kRows), hc ? "hers" : "MISSING");
}

// spawn row n from her limb with offsets (the units of her moves' own values); false = skipped, logged
bool spawn(int n, int limb, int fwd, int up, int side, const char *why)
{
	const uintptr_t f = me();
	uint64_t set = 0, cnt = 0;
	const char *no = !g_rows ? "no rows installed"
		: phase() != 4 ? "the round is over" // 2026-12-23 (author's crash): a shell spawned in her lose pose crashed the game
		: !rules::hers_now() || !t7::rd(f + 0x1528, set) || set != g_file.G ? "she is not playing from her own file"
		: !t7::rd(set + 0x188, cnt) || uint64_t(n) >= cnt ? "row outside her table"
		: nullptr;
	if (no)
		return logf("secret proj: %s - row %d skipped (%s)", why, n, no), false;
	rules::prop_run(f, 0x820C, limb), rules::prop_run(f, 0x820D, fwd), rules::prop_run(f, 0x820E, up), rules::prop_run(f, 0x820F, side);
	if (!rules::prop_run(f, 0x820B, n))
		return false;
	g_watch = 120, g_hp0 = health_get(opp());
	int slot = -1;
	for (int i = 0; i < 24 && slot < 0; ++i)
	{
		uint64_t row = 0;
		uint8_t on = 0;
		if (t7::rd(f + 0x28F0 + i * 0x90 + 0x58, row) && row == uint64_t(&g_rows[n * 42]) && t7::rd(f + 0x28F0 + i * 0x90 + 0x50, on) && on)
			slot = i;
	}
	logf("secret proj: %s - row %d spawned (hit level %X, slot %d)", why, n, g_rows[n * 42 + 14], slot);
	g_last_slot = slot;
	return true;
}

// S3b: launch the rocket of hand sd [right, left]. The game places it at its first update (exe+0x75FC60: slot +0x50
// "new" -> cleared, exe+0x757760 = start + velocity); from then it moves by +0x10 each frame, +0x34 = lifetime left,
// +0x30 = hits left (row +0x24 = 1), +0x28 = its row. The fist stays on the arm until the rocket is placed.
void rocket(int sd, const char *why)
{
	const Rocket &k = kRocket[sd];
	if (!g_att[sd].ok)
		return void(logf("secret proj: %s - no fist pose yet, rocket %s not launched", why, sd == 0 ? "right" : "left"));
	if (!spawn(k.row, -1, k.fwd, k.up, k.side * kSideSign, why) || g_last_slot < 0)
		return;
	Fly &fl = g_fly[sd];
	fl = Fly{};
	fl.on = true, fl.slot = g_last_slot, fl.row = uint64_t(&g_rows[k.row * 42]), fl.hp0 = health_get(opp()), fl.closest = 1e9f;
}
// the floor: the lowest point any of the player's bones reached in this fight (stages are flat; the recorded heights are
// from the floor). Game thread, each frame (rockets_tick).
float g_pfloor = 1e9f;
int g_fl_seen = 0, g_fl_bad = 0, g_fl_ok = 0, g_fl_n = 0; // frames: read, junk / no body, agreed; lows in a row
float g_fl_last[3] = {};
// S3b test 5 (2026-12-09): the floor stayed unknown for a whole fight -> a frame's lowest bone counts only when the last
// 3 sane frames agree within 5 cm (junk frames never do); counters go into the placement log
void floor_track()
{
	const int o = 1 - g_side;
	float m[22][40];
	if (o < 0 || o > 1 || !warmup::g_main_mats[o] || !t7::safe_copy(m, warmup::g_main_mats[o], sizeof m))
		return;
	++g_fl_seen;
	float lo = 1e9f, hi = -1e9f;
	for (int i = 0; i < 22; ++i)
	{
		for (int k = 28; k < 31; ++k)
			if (!std::isfinite(m[i][k]) || std::fabs(m[i][k]) > 1e5f)
				return void((++g_fl_bad, g_fl_n = 0));
		lo = m[i][29] < lo ? m[i][29] : lo, hi = m[i][29] > hi ? m[i][29] : hi;
	}
	if (hi - lo < 300.0f) // no body (an empty / zeroed buffer)
		return void((++g_fl_bad, g_fl_n = 0));
	g_fl_last[g_fl_n % 3] = lo, ++g_fl_n;
	if (g_fl_n < 3)
		return;
	const float a = g_fl_last[0], b = g_fl_last[1], c = g_fl_last[2];
	const float mx = a > b ? (a > c ? a : c) : (b > c ? b : c), mn = a < b ? (a < c ? a : c) : (b < c ? b : c);
	if (mx - mn > 50.0f)
		return;
	++g_fl_ok;
	if (mx < g_pfloor - 20.0f || g_pfloor > 1e8f)
		logf("secret proj: floor %.0f mm (the player's lowest bone, 3 frames agree; was %s%.0f)", mx, g_pfloor > 1e8f ? "unknown " : "",
			g_pfloor > 1e8f ? 0.0f : g_pfloor);
	if (mx < g_pfloor)
		g_pfloor = mx;
}
// the player's bones (world mm), nearest to P
float near_player(const float *P)
{
	const int o = 1 - g_side;
	float m[22][40], best = 1e9f;
	if (o < 0 || o > 1 || !warmup::g_main_mats[o] || !t7::safe_copy(m, warmup::g_main_mats[o], sizeof m))
		return best;
	for (int i = 0; i < 22; ++i)
	{
		const float dx = m[i][28] - P[0], dy = m[i][29] - P[1], dz = m[i][30] - P[2], d = std::sqrt(dx * dx + dy * dy + dz * dz);
		best = std::isfinite(d) && d < best ? d : best;
	}
	return best;
}
// the moment the game placed it: height from her floor, the side check (left), the flight direction
void placed(int sd, Fly &fl, uintptr_t sl, float *P, const float *V)
{
	const Rocket &k = kRocket[sd];
	const uintptr_t f = me();
	float O[3] = {};
	t7::safe_copy(O, f + 0x160, sizeof O);
	const float y0 = P[1];
	const bool fok = g_pfloor < 1e8f && g_pfloor <= O[1] && O[1] - g_pfloor < 4000.0f; // below her body point, within 4 m
	if (fok)
		P[1] = g_pfloor + float(k.up);
	float Vn[4] = { V[0], V[1], V[2], V[3] };
	if (sd == 1) // the left one: its horizontal flight turned kInward deg towards her centre line (through +0x160, along her facing)
	{
		float fw[2] = { V[0], V[2] };
		const float hs = std::sqrt(fw[0] * fw[0] + fw[1] * fw[1]);
		if (hs > 1)
		{
			fw[0] /= hs, fw[1] /= hs;
			const float dx = P[0] - O[0], dz = P[2] - O[2], al = dx * fw[0] + dz * fw[1];
			float lx = dx - al * fw[0], lz = dz - al * fw[1];
			const float ll = std::sqrt(lx * lx + lz * lz);
			if (ll > 1)
			{
				lx /= ll, lz /= ll;
				const float c = std::cos(kInward * 0.01745329f), sn = std::sin(kInward * 0.01745329f);
				Vn[0] = hs * (c * fw[0] - sn * lx), Vn[2] = hs * (c * fw[1] - sn * lz);
				guarded_write(sl + 0x10, Vn, 3 * sizeof(float));
			}
		}
	}
	V = Vn;
	guarded_write(sl, P, 3 * sizeof(float));
	const Attached &at_ = g_att[sd];
	memcpy(fl.W0, at_.W, sizeof fl.W0), memcpy(fl.c0, at_.c, sizeof fl.c0), memcpy(fl.a0, at_.a, sizeof fl.a0);
	memcpy(fl.pos, P, sizeof fl.pos), memcpy(fl.start, P, sizeof fl.start);
	const float vl = std::sqrt(V[0] * V[0] + V[1] * V[1] + V[2] * V[2]);
	for (int i = 0; i < 3; ++i)
		fl.dir[i] = vl > 0 ? V[i] / vl : 0.0f;
	fl.placed = true;
	if (fok && at_.a[1] < -0.05f) // the fist's pointing line down to the floor: how far ahead of her it meets it
	{
		const float t = (g_pfloor - at_.c[1]) / at_.a[1], hx = at_.c[0] + t * at_.a[0] - O[0], hz = at_.c[2] + t * at_.a[2] - O[2];
		const float px = P[0] - O[0], pz = P[2] - O[2], pl = std::sqrt(px * px + pz * pz);
		if (pl > 1)
			logf("secret proj: %s fist aims at the floor %.0f mm ahead of her, %.0f to the side (the rocket starts %.0f ahead)", sd == 0 ? "right" : "left",
				(hx * px + hz * pz) / pl, (hz * px - hx * pz) / pl, pl);
	}
	logf("secret proj: floor frames read %d, junk %d, agreed %d", g_fl_seen, g_fl_bad, g_fl_ok);
	logf("secret proj: %s rocket placed - slot %d at (%.0f, %.0f, %.0f) (game's height %.0f, floor %s%.0f - the player's lowest bone), speed (%.1f, %.1f, %.1f), her "
		 "+0x160 (%.0f, %.0f, %.0f), fist (%.0f, %.0f, %.0f), player %.0f mm away", sd == 0 ? "right" : "left", fl.slot, P[0], P[1], P[2], y0,
		fok ? "" : "unknown ", fok ? g_pfloor : 0.0f, V[0], V[1], V[2], O[0], O[1], O[2], at_.c[0], at_.c[1], at_.c[2], near_player(P));
}
// each frame: launches; the flying fists follow their projectile until it is gone (hit / lifetime / round over)
void rockets_tick()
{
	const uintptr_t f = me();
	for (int sd = 0; sd < 2; ++sd)
	{
		const int ri = sd == 0 ? 1 : 0; // rules use [left, right]
		if (sd == 0)
			floor_track();
		if (rules::g_rocket_req[ri].exchange(0))
			rocket(sd, sd == 0 ? "right hand fired" : "left hand fired");
		Fly &fl = g_fly[sd];
		if (!fl.on)
			continue;
		const uintptr_t sl = f + 0x28F0 + fl.slot * 0x90;
		uint8_t fresh = 0;
		uint64_t row = 0, row0 = 0;
		float P[4] = {}, V[4] = {}, life = 0;
		int hits = 0;
		const bool ok = t7::rd(sl + 0x50, fresh) && t7::rd(sl + 0x28, row) && t7::rd(sl + 0x58, row0) && t7::rd(sl + 0x34, life) && t7::rd(sl + 0x30, hits) &&
			t7::safe_copy(P, sl, sizeof P) && t7::safe_copy(V, sl + 0x10, sizeof V);
		const int hp = health_get(opp());
		const char *why = !rules::g_hand_gone[ri] ? "hands back"
			: !ok || row0 != fl.row ? "slot reused / unreadable"
			: fresh ? (++fl.wait > 30 ? "never placed" : nullptr)
			: row != fl.row ? "slot reused"
			: hp < fl.hp0 ? "it hit"
			: hits <= 0 ? "hit used up"
			: life <= 0 ? "ran out"
			: nullptr;
		if (!why && !fresh)
		{
			if (!fl.placed)
				placed(sd, fl, sl, P, V);
			else
			{
				const float dx = P[0] - fl.pos[0], dy = P[1] - fl.pos[1], dz = P[2] - fl.pos[2];
				if (fl.n == 1 || fl.n % 10 == 0)
					logf("secret proj: %s rocket frame %d at (%.0f, %.0f, %.0f), moved %.0f mm, life %.1f, hits %d", sd == 0 ? "right" : "left", fl.n, P[0], P[1],
						P[2], std::sqrt(dx * dx + dy * dy + dz * dz), life, hits);
				memcpy(fl.pos, P, sizeof fl.pos);
			}
			const float d = near_player(P);
			fl.closest = d < fl.closest ? d : fl.closest;
			++fl.n;
		}
		if (why)
		{
			if (fl.placed && (hp < fl.hp0 || hits <= 0 || life <= 0)) // S7d: it hit / used up / ran out
				impact(fl.pos, sd == 0 ? "right rocket" : "left rocket");
			logf("secret proj: %s rocket over after %d frames (%s; life %.1f, hits %d, player health %d -> %d, nearest %.0f mm)", sd == 0 ? "right" : "left",
				fl.n, why, life, hits, fl.hp0, hp, fl.closest);
			fl.on = false;
		}
	}
}

// game thread, once a frame
// ---------------------------------------------------------------- S3.7: gatling hits at range
// ADDITIONAL 3: each barrage is an ~8.7 m line from the muzzle, swept by her arm over the fire window, tested every frame
// against the player; one hit of 36 per barrage (reaction 241 from her file), never a second; unblockable (author
// 2026-12-09). The beam = the recorded path (author 2026-12-09: "works perfectly", chosen over our gun's barrel line) in
// her frame frozen at fire start (facing = int16 at +0xEE x 2pi/65536 as the game's own projectiles: forward (sin, 0,
// cos), the recordings' "right" (cos, 0, -sin); origin her +0x160, heights from the floor); a hit within kBeamR of a
// player bone. On contact the hit is the game's own: a still projectile placed on the touched bone. A barrage whose move
// already hit the player (touching range) adds none.
#include "secret_boss_beam.inc"
struct Beam { int move, start, len; const float (*t)[6]; };
constexpr Beam kBeams[] = { { 133, 90, 54, kBeam133 }, { 134, 90, 54, kBeam134 }, { 135, 90, 54, kBeam134 }, { 137, 10, 74, kBeam137 } };
constexpr float kBeamR = 250.0f; // mm around the beam (author-tested 2026-12-09)
std::atomic<uint32_t> g_spin_hits{ 0 }; // numbers the spin hits in the log
struct Barrage { const Beam *b; int fr_last, hp0, cfr; bool frozen, done, prev, logged, has_muz; float O[3], F[2], Rt[2], floor, pD[3], pB[3], closest, muz[3]; };
Barrage g_bar = {};
// the hit projectiles in flight (gatling + barrage; a barrage's two arms can hit 2 frames apart): hit = its hits left
// went to 0 (the game leaves the slot with its life) - so each shot knows its own hit even with two out
struct Shot { bool on, placed; int slot, wait, bone, hp0, row; const char *who; int want; }; // want: exact damage (S4), 0 = none
Shot g_shots[4] = {};
int g_shot_hit_tick = -1, g_tickn = 0; // the tick a shot last registered a hit, ticks so far

bool player_bones(float (*m)[40])
{
	const int o = 1 - g_side;
	if (o < 0 || o > 1 || !warmup::g_main_mats[o] || !t7::safe_copy(m, warmup::g_main_mats[o], 22 * 40 * sizeof(float)))
		return false;
	for (int i = 0; i < 22; ++i)
		for (int k = 28; k < 31; ++k)
			if (!std::isfinite(m[i][k]) || std::fabs(m[i][k]) > 1e5f)
				return false;
	return true;
}
float seg_dist(const float *p, const float *a, const float *b)
{
	float ab[3], ap[3], l2 = 0, t = 0;
	for (int k = 0; k < 3; ++k)
		ab[k] = b[k] - a[k], ap[k] = p[k] - a[k], l2 += ab[k] * ab[k], t += ap[k] * ab[k];
	t = l2 > 0 ? t / l2 : 0;
	t = t < 0 ? 0 : t > 1 ? 1 : t;
	float d = 0;
	for (int k = 0; k < 3; ++k)
		d += (ap[k] - t * ab[k]) * (ap[k] - t * ab[k]);
	return std::sqrt(d);
}
void barrage_end(Barrage &g, const char *why)
{
	if (g.frozen && !g.logged)
	{
		logf("secret gatling: move %d barrage over (%s) - closest pass %.0f mm at fire frame %d", g.b ? g.b->move : -1, why, g.closest, g.cfr);
		if (g.has_muz)
			wfx(kWfxSmoke, g.muz, "gatling barrel"); // S7d
	}
	g.logged = true;
}
bool row_busy(int row)
{
	for (const Shot &h : g_shots)
		if (h.on && h.row == row)
			return true;
	return false;
}
bool shot_fire(int row, int bone, const char *who, int want = 0)
{
	Shot *f = nullptr;
	for (Shot &h : g_shots)
		if (!h.on)
			f = &h;
	if (!f || row_busy(row) || !spawn(row, -1, 0, 0, 0, who) || g_last_slot < 0)
		return false;
	*f = Shot{ true, false, g_last_slot, 0, bone, health_get(opp()), row, who, want };
	return true;
}
int spin_hit(); // S3.8: a barrage hit registered -> its damage in the original's row (below)
int g_hp_tick = -1; // the player's health at the end of the last tick (after our corrections)
void shot_tick()
{
	const uintptr_t o = opp();
	int base = g_hp_tick; // barrage hits this tick: from the health before them, each its exact damage
	bool fix = false;
	for (Shot &h : g_shots)
	{
		if (!h.on)
			continue;
		const uintptr_t sl = me() + 0x28F0 + h.slot * 0x90;
		uint8_t fresh = 0;
		uint64_t row0 = 0;
		float life = 0;
		int hits = 0;
		const int hp = health_get(opp());
		if (!t7::rd(sl + 0x50, fresh) || !t7::rd(sl + 0x58, row0) || row0 != uint64_t(&g_rows[h.row * 42]) || !t7::rd(sl + 0x34, life) ||
			!t7::rd(sl + 0x30, hits))
		{
			logf("secret %s: hit projectile gone (player health %.1f -> %.1f)", h.who, h.hp0 / 65536.0, hp / 65536.0), h.on = false;
			continue;
		}
		if (fresh)
		{
			if (++h.wait > 30)
				logf("secret %s: hit projectile never placed", h.who), h.on = false;
			continue;
		}
		if (!h.placed)
		{
			float m[22][40];
			if (player_bones(m))
				guarded_write(sl, &m[h.bone][28], 3 * sizeof(float)), h.placed = true;
			continue;
		}
		if (life <= 0 || hits <= 0)
		{
			logf("secret %s: hit projectile over - %s (player health %.1f -> %.1f)", h.who, hits <= 0 ? "it hit" : "no hit", h.hp0 / 65536.0, hp / 65536.0);
			if (hits <= 0)
			{
				g_shot_hit_tick = g_tickn;
				if (h.row != kRowGatling && h.want > 0 && base >= 0) // (the gatling keeps the game's own damage)
				{
					base = std::max(0, base - (h.want << 16)), fix = true;
					logf("secret %s: hit - damage %d (the game's own hit took %.1f)", h.who, h.want, (g_hp_tick - hp) / 65536.0);
				}
				else if (h.row >= kRowSpin0 && h.row < kRowSpin0 + 4 && base >= 0)
				{
					const int want = spin_hit();
					base = std::max(0, base - (want << 16)), fix = true;
					logf("secret spin: hit %d - damage %d (the game's own hit took %.1f)", g_spin_hits.load(), want, (g_hp_tick - hp) / 65536.0);
				}
			}
			h.on = false;
		}
	}
	// a K.O. the game already gave stays; after the round (K.O. / time) a late hit takes nothing - the game's own hit then
	// takes 0 too (2026-12-23: a shell after her K.O. took the winner's health 2 -> 0)
	if (fix && phase() == 4 && health_get(o) > 0)
		health_set(o, base);
	g_hp_tick = health_get(o);
}
void gatling_tick()
{
	const uintptr_t f = me();
	Barrage &g = g_bar;
	const int mv = cur_id();
	int fr = 0;
	t7::rd(f + 0x1D4, fr);
	const Beam *b = nullptr;
	for (const Beam &k : kBeams)
		if (k.move == mv)
			b = &k;
	if (!b || !rules::hers_now())
	{
		if (g.b)
			barrage_end(g, "move over");
		g = Barrage{};
		return;
	}
	if (g.b != b || fr < g.fr_last)
	{
		if (g.b)
			barrage_end(g, "move over");
		g = Barrage{};
		g.b = b, g.hp0 = health_get(opp()), g.closest = 1e9f, g.cfr = -1;
	}
	g.fr_last = fr;
	const int k = fr - b->start;
	if (k < 0)
		return;
	if (k >= b->len)
		return barrage_end(g, g.done ? "hit" : "fire window over");
	if (!g.frozen)
	{
		int16_t yaw = 0;
		t7::safe_copy(g.O, f + 0x160, sizeof g.O), t7::rd(f + 0xEE, yaw);
		const float th = float(yaw) * 9.58738e-5f;
		g.F[0] = std::sin(th), g.F[1] = std::cos(th), g.Rt[0] = std::cos(th), g.Rt[1] = -std::sin(th);
		const bool fok = g_pfloor < 1e8f && g_pfloor <= g.O[1] && g.O[1] - g_pfloor < 4000.0f;
		g.floor = fok ? g_pfloor : 0.0f;
		g.frozen = true;
		float m[22][40];
		float pb = 0;
		if (player_bones(m))
		{
			const float dx = m[0][28] - g.O[0], dz = m[0][30] - g.O[2];
			pb = std::atan2(dx * g.Rt[0] + dz * g.Rt[1], dx * g.F[0] + dz * g.F[1]) * 57.29578f;
		}
		logf("secret gatling: move %d fires - her +0x160 (%.0f, %.0f, %.0f), facing %d (%.2f, %.2f), floor %s%.0f, the player at %.0f deg",
			b->move, g.O[0], g.O[1], g.O[2], int(yaw), g.F[0], g.F[1], fok ? "" : "unknown ", g.floor, pb);
	}
	float D[3], B[3];
	auto w = [&](const float *v, float *o) {
		o[0] = g.O[0] + v[0] * g.Rt[0] + v[2] * g.F[0], o[1] = g.floor + v[1], o[2] = g.O[2] + v[0] * g.Rt[1] + v[2] * g.F[1];
	};
	w(b->t[k], D), w(b->t[k] + 3, B);
	if (k % kWfxEvery == 0) // S7d: muzzle flash
		wfx(kWfxFlash, D, "gatling");
	memcpy(g.muz, D, sizeof D), g.has_muz = true;
	if (g.done)
		return;
	if (health_get(opp()) < g.hp0)
		return void((g.done = true, logf("secret gatling: move %d hit at touching range first - no beam hit", b->move)));
	float m[22][40];
	if (player_bones(m))
	{
		float best = 1e9f;
		int bone = -1;
		for (int st = g.prev ? 1 : 4; st <= 4; ++st) // the sweep since the last frame, in 4 steps
		{
			const float t = st / 4.0f;
			float a[3], c[3];
			for (int i = 0; i < 3; ++i)
				a[i] = g.pD[i] + (D[i] - g.pD[i]) * t, c[i] = g.pB[i] + (B[i] - g.pB[i]) * t;
			if (!g.prev)
				memcpy(a, D, sizeof a), memcpy(c, B, sizeof c);
			for (int i = 0; i < 22; ++i)
				if (const float d = seg_dist(&m[i][28], a, c); d < best)
					best = d, bone = i;
		}
		if (best < g.closest)
			g.closest = best, g.cfr = k;
		if (bone >= 0 && best < kBeamR)
		{
			const float dx = m[bone][28] - D[0], dy = m[bone][29] - D[1], dz = m[bone][30] - D[2];
			logf("secret gatling: move %d beam touches the player at fire frame %d (bone %d, %.0f mm off the line, %.0f mm from the muzzle)", b->move, k, bone,
				best, std::sqrt(dx * dx + dy * dy + dz * dz));
			g.done = true;
			shot_fire(kRowGatling, bone, "gatling");
		}
	}
	memcpy(g.pD, D, sizeof D), memcpy(g.pB, B, sizeof B), g.prev = true;
}

// ---------------------------------------------------------------- S3.8: the both-arms barrage 138 <-> 139
// ADDITIONAL 3 (the project log "S3.8 research"): both guns spin full circles round her over 138's move frames 55-239, each a
// line from its muzzle to ~10 m (recorded, types 43 / 44, her frame at fire start); every pass over the player hits
// (her 139 loop re-arms the hit); damage falls 14, 7, 6, 6, 5, then 5 - and 1 for a hit within 4 frames of the last
// one or on a player lying on the floor; a barrage that catches a player already in a hit reaction starts at 7.
// Unblockable, ducked by crouching (author 2026-12-09; her hit level 0x806). 139 = the same animation and timeline (the
// move frame carries on): one barrage. Each arm re-arms once its beam is clear of the player again (kBeamR + 150 mm).
// T7 shrinks follow-up hits by itself (S3.8a log: 14, 4, 2, 2, 1 dealt), so each hit's damage is set exactly: health
// before the hit minus the row's value - her own touching-range hit (a health drop no shot registered) too.
constexpr int kSpinStart = 55, kSpinLen = 185, kSpinDmg[5] = { dmg12(14), dmg12(7), dmg12(6), dmg12(6), dmg12(5) }; // S8.11: 17, 8, 7, 7, 6
struct SpinArm { bool armed, prev, ducked; float pD[3], pB[3], closest; };
struct Spin { bool on, frozen; int mv, fr, k, t, n, idx, last_t, hp_seen, hp0; float O[3], F[2], Rt[2], floor; SpinArm arm[2]; };
Spin g_spin = {};


void spin_end(const char *why)
{
	Spin &s = g_spin;
	if (s.on && s.frozen)
	{
		const int d = (s.hp0 - health_get(opp()));
		logf("secret spin: barrage over (%s) - %d hit(s), the player lost %.1f; closest passes L %.0f / R %.0f mm", why, s.n, d / 65536.0, s.arm[0].closest,
			s.arm[1].closest);
		for (int a = 0; a < 2; ++a) // S7d: smoke at both muzzles
			if (s.arm[a].prev)
				wfx(kWfxSmoke, s.arm[a].pD, a == 0 ? "left gun barrel (spin)" : "right gun barrel (spin)");
	}
	s = Spin{};
}
// the damage the barrage's next hit gets (and counts it when `take`)
int spin_next(bool take);
int spin_hit() { return spin_next(true); }
int spin_next(bool take)
{
	Spin &s = g_spin;
	uint32_t st = 0;
	t7::rd(opp() + 0x264, st);
	const bool chip = (s.n > 0 && s.t - s.last_t <= 4) || (st & 4);
	int idx = s.idx;
	if (s.n == 0 && (st & 0x400)) // caught inside another combo
		idx = std::max(idx, 1);
	const int want = chip ? 1 : kSpinDmg[std::min(idx, 4)];
	if (take)
	{
		if (!chip)
			s.idx = idx + 1;
		++s.n, s.last_t = s.t, ++g_spin_hits;
	}
	return want;
}
void spin_tick()
{
	Spin &s = g_spin;
	const int mv = cur_id();
	int fr = 0;
	t7::rd(me() + 0x1D4, fr);
	if ((mv != 138 && mv != 139) || !rules::hers_now())
	{
		if (s.on)
			spin_end("move over");
		return;
	}
	if (!s.on)
	{
		spin_end("");
		s.on = true, s.mv = mv, s.fr = fr, s.k = -1000, s.last_t = -1000, s.hp_seen = s.hp0 = health_get(opp());
		s.arm[0].armed = s.arm[1].armed = true, s.arm[0].closest = s.arm[1].closest = 1e9f;
	}
	else if (mv != s.mv)
		logf("secret spin: %d -> %d at move frame %d (the frame before: %d)", s.mv, mv, fr, s.fr);
	s.mv = mv, s.fr = fr, ++s.t;
	// her own hit (touching range): a health drop no shot of ours registered this tick
	const int hp = health_get(opp());
	if (hp < s.hp_seen && g_shot_hit_tick != g_tickn && s.frozen)
	{
		const int w = spin_next(true), fixd = std::max(0, s.hp_seen - (w << 16));
		logf("secret spin: her own hit at move frame %d - hit %d, damage %d (the game's own hit took %.1f)", fr, s.n, w, (s.hp_seen - hp) / 65536.0);
		if (hp > 0)
			health_set(opp(), fixd), g_hp_tick = fixd;
	}
	s.hp_seen = health_get(opp());
	const int k = fr - kSpinStart;
	if (k < 0 || k >= kSpinLen)
		return void(s.arm[0].prev = s.arm[1].prev = false);
	const uintptr_t f = me();
	if (!s.frozen)
	{
		int16_t yaw = 0;
		t7::safe_copy(s.O, f + 0x160, sizeof s.O), t7::rd(f + 0xEE, yaw);
		const float th = float(yaw) * 9.58738e-5f;
		s.F[0] = std::sin(th), s.F[1] = std::cos(th), s.Rt[0] = std::cos(th), s.Rt[1] = -std::sin(th);
		const bool fok = g_pfloor < 1e8f && g_pfloor <= s.O[1] && s.O[1] - g_pfloor < 4000.0f;
		s.floor = fok ? g_pfloor : 0.0f;
		s.frozen = true;
		logf("secret spin: barrage fires (move %d frame %d) - her +0x160 (%.0f, %.0f, %.0f), facing %d, floor %s%.0f, distance %.0f", mv, fr, s.O[0], s.O[1],
			s.O[2], int(yaw), fok ? "" : "unknown ", s.floor, rules::dist_mm());
	}
	const bool step = k == s.k + 1;
	if (!step && s.k != -1000)
		logf("secret spin: the move frame jumped %d -> %d (no sweep between)", s.k + kSpinStart, fr);
	s.k = k;
	uint32_t pst = 0;
	t7::rd(opp() + 0x264, pst);
	const bool crouch = (pst & 0x407) == 1; // T7's own "opponent crouching" (test 67): her 0x806 can't touch them
	float m[22][40];
	if (!player_bones(m))
		return;
	for (int a = 0; a < 2; ++a)
	{
		SpinArm &A = s.arm[a];
		const float *v = (a == 0 ? kBeam138L : kBeam138R)[k];
		float D[3], B[3];
		auto w = [&](const float *u, float *o) {
			o[0] = s.O[0] + u[0] * s.Rt[0] + u[2] * s.F[0], o[1] = s.floor + u[1], o[2] = s.O[2] + u[0] * s.Rt[1] + u[2] * s.F[1];
		};
		w(v, D), w(v + 3, B);
		if (step && k % kWfxEvery == a) // S7d: muzzle flash (the arms take turns)
			wfx(kWfxFlash, D, a == 0 ? "left gun (spin)" : "right gun (spin)", a == 0 ? 1 : 0);
		float best = 1e9f;
		int bone = -1;
		const bool sweep = A.prev && step;
		for (int st = sweep ? 1 : 4; st <= 4; ++st)
		{
			const float t = st / 4.0f;
			float p[3], c[3];
			for (int i = 0; i < 3; ++i)
				p[i] = sweep ? A.pD[i] + (D[i] - A.pD[i]) * t : D[i], c[i] = sweep ? A.pB[i] + (B[i] - A.pB[i]) * t : B[i];
			for (int i = 0; i < 22; ++i)
				if (const float d = seg_dist(&m[i][28], p, c); d < best)
					best = d, bone = i;
		}
		A.closest = std::min(A.closest, best);
		if (A.armed && bone >= 0 && best < kBeamR && crouch)
		{
			if (!A.ducked)
				logf("secret spin: %s arm passes over the crouching player at move frame %d (%.0f mm off the line) - no hit", a == 0 ? "left" : "right", fr, best);
			A.ducked = true;
		}
		else if (A.armed && bone >= 0 && best < kBeamR && g_spin_rows)
		{
			int row = -1;
			for (int i = 0; i < 4 && row < 0; ++i)
				if (!row_busy(kRowSpin0 + i))
					row = kRowSpin0 + i;
			const float dx = m[bone][28] - D[0], dy = m[bone][29] - D[1], dz = m[bone][30] - D[2];
			if (row >= 0 && shot_fire(row, bone, "spin"))
			{
				A.armed = false;
				logf("secret spin: %s arm touches the player at move frame %d (bone %d, %.0f mm off the line, %.0f mm from the muzzle, state %X)",
					a == 0 ? "left" : "right", fr, bone, best, std::sqrt(dx * dx + dy * dy + dz * dz), pst);
			}
		}
		else if (!A.armed && best > kBeamR + 150.0f)
			A.armed = true;
		if (best > kBeamR + 150.0f)
			A.ducked = false;
		memcpy(A.pD, D, sizeof D), memcpy(A.pB, B, sizeof B), A.prev = true;
	}
}

// ---------------------------------------------------------------- S4: the cannon shells (move 146)
// ADDITIONAL 3 (the project log "S4 research", 12 recordings): 146 sends up one shell that comes down 4 times. Each drop starts
// 7.2 m above the floor (7039 mm) straight above where the player stood 23 frames before, and falls 400 mm a frame to the
// floor (19 frames); nothing homes. Game frames after 146 starts: +246 / +285 / +322 / +358, but the FIRST cannon shot of
// a fight +195 / +235 / +269 / +302 (author 2026-12-09: copy the original). The shell outlives the move. Each drop hits
// once: 18, or 9 when the player is still reeling (hurt in the last 40 frames: s3 33 frames apart -> reduced, 43 -> full;
// author: set exactly, per the original); unblockable, crouching too (0x707); reaction her 237. The hit is the game's
// own: a still projectile placed on the touched bone (as the gatling's), the damage then set exactly.
constexpr int kShellAt[2][4] = { { 246, 285, 322, 358 }, { 195, 235, 269, 302 } }; // [normal, first of the fight]
constexpr int kShellAim = 23, kShellFall = 19, kShellReel = 40;
constexpr float kShellTop = 7039.0f, kShellStep = 400.0f, kShellR = 250.0f;
std::atomic<uint32_t> g_shells{ 0 }; // numbers the cannon shots in the log
struct Drop { int state; float x, z, floor, y, py, closest; }; // state 0 waiting, 1 aimed, 2 falling, 3 over
struct Cannon { bool on, early, rose; int t0, n; Drop d[4]; };
// S4a fix (2026-12-09): shots run side by side - a new 146 while an earlier shot's drops are still due no longer
// replaces it (the original's shells are separate projectiles: both carry on)
Cannon g_cans[3] = {};
bool g_can_first = true;                 // the next cannon shot is the fight's first
int g_last_mv = -1, g_last_fr = 0, g_hurt_tick = -1000, g_hp_seen2 = -1;
// S4.4: the pod's track frame (kPodHold = at rest); S4.4b: timed on game frames since 146 started (g_pod_t0)
int g_pod = podt::kPodHold, g_pod_t0 = 0;
// S4.3b: at the launch (game frame 139 of 146 - the projectile's spawn in the recordings, both timings) 3 shells rise out
// of the pod's tubes, kRiseGap frames apart: out along the tube, then steering up and speeding up, gone once they are
// as high as the drops start (floor + 7039 mm). Visual only (the recordings hold no rising path: the point waits at
// her arm, then appears at the top).
constexpr int kShellLaunch = 139, kRiseGap = 6, kRiseLife = 60;
constexpr float kRiseV0 = 120.0f, kRiseAcc = 30.0f, kRiseVmax = 450.0f, kRiseSteer = 0.12f;
struct Rise { bool on; int t; float p[3], d[3], v, top; };
Rise g_rise[3] = {};
void rise_start(int i)
{
	if (!g_tube_ok)
		return;
	Rise &r = g_rise[i];
	r = Rise{};
	r.on = true, r.v = kRiseV0;
	memcpy(r.p, g_tube_p[i], sizeof r.p), memcpy(r.d, g_tube_d[i], sizeof r.d);
	r.top = (g_pfloor < 1e8f ? g_pfloor : r.p[1] - 2500.0f) + kShellTop;
}
void rise_tick()
{
	for (Rise &r : g_rise)
	{
		if (!r.on)
			continue;
		r.d[1] += kRiseSteer; // steer towards straight up
		const float n = std::sqrt(r.d[0] * r.d[0] + r.d[1] * r.d[1] + r.d[2] * r.d[2]);
		for (int c = 0; c < 3; ++c)
			r.d[c] /= n, r.p[c] += r.d[c] * r.v;
		r.v = std::min(kRiseVmax, r.v + kRiseAcc);
		if (++r.t > kRiseLife || r.p[1] > r.top)
			r.on = false;
	}
}
void shells_show() // the falling drops first (they hit), then the rising shells
{
	int nv = 0;
	for (Cannon &c : g_cans)
		for (Drop &d : c.d)
			if (c.on && d.state == 2 && nv < podt::kShells)
			{
				ShellVis &v = g_shell_vis[nv++];
				v.on = true, v.p[0] = d.x, v.p[1] = d.y, v.p[2] = d.z, v.d[0] = 0, v.d[1] = -1, v.d[2] = 0;
			}
	for (Rise &r : g_rise)
		if (r.on && nv < podt::kShells)
		{
			ShellVis &v = g_shell_vis[nv++];
			v.on = true;
			memcpy(v.p, r.p, sizeof v.p), memcpy(v.d, r.d, sizeof v.d);
		}
	for (; nv < podt::kShells; ++nv)
		g_shell_vis[nv].on = false;
}

void cannon_start(const char *why)
{
	Cannon *c = nullptr;
	for (Cannon &k : g_cans) // a free one, else the oldest
		if (!c || (!k.on && c->on) || (k.on == c->on && k.t0 < c->t0))
			c = &k;
	if (c->on)
		logf("secret shell: cannon shot %d dropped for a new one (3 already falling)", c->n);
	*c = Cannon{};
	c->on = true, c->early = g_can_first, c->t0 = g_tickn, c->n = int(++g_shells), g_can_first = false;
	logf("secret shell: cannon shot %d (%s) - %s timing, drops at +%d / +%d / +%d / +%d", c->n, why, c->early ? "first of the fight: early" : "normal",
		kShellAt[c->early][0], kShellAt[c->early][1], kShellAt[c->early][2], kShellAt[c->early][3]);
}
void shells_tick()
{
	const uintptr_t o = opp();
	// the player's last damage (for "still reeling")
	const int hp = health_get(o);
	if (g_hp_seen2 >= 0 && hp < g_hp_seen2)
		g_hurt_tick = g_tickn;
	g_hp_seen2 = hp;
	if (!secret::g_boss_fight)
	{
		g_can_first = true, g_last_mv = -1;
		for (Cannon &c : g_cans)
			if (c.on)
				logf("secret shell: cannon shot %d cancelled (fight over)", c.n), c = Cannon{};
		g_pod = pod_lo(), g_pod_f = g_pod;
		for (Rise &r : g_rise)
			r.on = false;
		shells_show();
		return;
	}
	const int mv = cur_id();
	int fr = 0;
	t7::rd(me() + 0x1D4, fr);
	if (mv == 146 && rules::hers_now() && (g_last_mv != 146 || fr < g_last_fr))
		cannon_start("her move 146"), g_pod_t0 = g_tickn;
	g_last_mv = mv, g_last_fr = fr;
	{ // S4.4: the pod - its track frame = her move frame in 146 (from its rest frame lo), then back to rest a frame a frame
		const int lo = pod_lo(); // S8.6: 0 (folded)
		const bool in = mv == 146 && rules::hers_now();
		const int mf = g_tickn - g_pod_t0, prev = g_pod; // game frames since 146 started
		const int tf = mf; // the original's timing and speed (author-tested)
		if (in)
			g_pod = std::max(std::clamp(tf, lo, podt::kPodFrames - 1), g_pod - 1);
		else
			g_pod = std::max(lo, g_pod - 1);
		if (prev == lo && g_pod > prev)
			logf("secret pod: opens (game frame %d of 146, track frame %d)", mf, g_pod);
		if (prev < 93 && g_pod >= 93)
			logf("secret pod: covers open (game frame %d of 146)", mf);
		if (prev > lo && g_pod == lo)
			logf("secret pod: back at rest");
		g_pod_f = g_pod;
	}
	float m[22][40];
	const bool bones = player_bones(m);
	for (Cannon &c : g_cans)
	{
	if (!c.on)
		continue;
	// round over (2026-12-23, author's crash: shells went on into her lose pose; rules::hers_now() stays true after a
	// K.O.): during the K.O. part (phase 5) the falling shells still land, without hitting, and no new one aims;
	// after it (or another round state) the shot is cancelled
	const int ph = phase();
	if (!rules::hers_now() || (ph != 4 && ph != 5))
	{
		logf("secret shell: cannon shot %d cancelled (round over)", c.n), c = Cannon{};
		continue;
	}
	const int t = g_tickn - c.t0;
	if (!c.rose && t >= kShellLaunch) // S4.3b: the launch - 3 shells rise out of the tubes
	{
		c.rose = true;
		logf("secret shell: cannon shot %d launches (game frame %d) - 3 shells rise out of the pod%s", c.n, t, g_tube_ok ? "" : " (no pod pose yet: none shown)");
	}
	for (int i = 0; i < 3; ++i)
		if (t == kShellLaunch + i * kRiseGap)
			rise_start(i);
	bool busy = false;
	for (int i = 0; i < 4; ++i)
	{
		Drop &d = c.d[i];
		const int at = kShellAt[c.early][i];
		if (d.state == 0 && ph != 4)
			d.state = 3; // after the K.O.: this drop never comes
		if (d.state == 0 && t >= at - kShellAim && bones)
		{
			float lo = 1e9f;
			for (int b = 0; b < 22; ++b)
				lo = std::min(lo, m[b][29]);
			const bool fok = g_pfloor < 1e8f;
			d.x = m[0][28], d.z = m[0][30], d.floor = fok ? g_pfloor : lo, d.state = 1, d.closest = 1e9f;
			logf("secret shell: shot %d drop %d aims at the player's spot (%.0f, %.0f), floor %.0f%s - falls in %d frames", c.n, i + 1, d.x, d.z, d.floor,
				fok ? "" : " (lowest bone)", kShellAim);
		}
		if (d.state == 1 && t >= at)
			d.state = 2, d.py = d.floor + kShellTop + kShellStep;
		if (d.state == 2)
		{
			const int k = t - at; // fall frame
			d.y = d.floor + kShellTop - kShellStep * float(k);
			if (bones)
			{
				const float a[3] = { d.x, d.py, d.z }, b[3] = { d.x, d.y, d.z };
				float best = 1e9f;
				int bone = -1;
				for (int j = 0; j < 22; ++j)
					if (const float e = seg_dist(&m[j][28], a, b); e < best)
						best = e, bone = j;
				d.closest = std::min(d.closest, best);
				if (bone >= 0 && best < kShellR && g_shell_row && ph == 4)
				{
					const bool reel = g_tickn - g_hurt_tick <= kShellReel;
					const int want = reel ? dmg12(9) : dmg12(18); // S8.11: 11 / 22
					const float px = m[0][28] - d.x, pz = m[0][30] - d.z;
					if (shot_fire(kRowShell, bone, "shell", want))
					{
						{ const float P[3] = { d.x, d.y, d.z }; impact(P, "shell (hit)"); } // S7d
						logf("secret shell: shot %d drop %d touches the player at fall frame %d (bone %d, %.0f mm, the player %.0f mm from the aim) - damage %d%s", c.n, i + 1, k,
							bone, best, std::sqrt(px * px + pz * pz), want, reel ? " (still reeling)" : "");
						d.state = 3;
					}
				}
			}
			d.py = d.y;
			if (d.state == 2 && k >= kShellFall)
			{
				const float px = bones ? m[0][28] - d.x : 0, pz = bones ? m[0][30] - d.z : 0;
				logf("secret shell: shot %d drop %d reached the floor - no hit (closest %.0f mm, the player %.0f mm from the aim)", c.n, i + 1, d.closest,
					std::sqrt(px * px + pz * pz));
				{ const float P[3] = { d.x, d.floor, d.z }; impact(P, "shell (floor)"); } // S7d
				d.state = 3;
			}
		}
		busy |= d.state != 3;
	}
	if (!busy)
		logf("secret shell: cannon shot %d over", c.n), c = Cannon{};
	}
	rise_tick();
	shells_show(); // S4.3: the falling drops' shells on her model
}

// ---------------------------------------------------------------- S5a: the neck laser (move 169), gameplay
// ADDITIONAL 3 section 3 (the project log "S5 research"): at move frame 160 she marks the player's spot on the floor (cue 0x738
// yukanuke01 - sound 24 of bse.dat, a move event); the mark creeps toward the player for a short while (it settled
// 466-661 mm from the player's ~f185 spot), then stays. 121 GAME frames after f160 (not move frames: in phase 4 the move
// runs 1.5x, the timer does not) the floor gives way there (cue 0x739 yukanuke02 = sound 25, played here). The original
// K.O.s a player on the spot; ours (decision 5): a player within kNeckR mm (the player's root, floor plane - a jump
// does not save) takes kNeckPct % of their full bar (their health at "Fight!"), unblockable, her reaction 167, as the
// shells' hit (a still projectile on the player, damage set exactly). Interrupting her after f160 does not stop it (the
// original's hole came even after its marker vanished); a round's end does. The creep speed is not in the data (the
// recorded paths mix frames): author-tested values; drawn since S5b (beam + floor ring).
constexpr int kNeckMark = 160, kNeckCreep = 25, kNeckTimer = 121, kSndLock = 24, kSndDrop = 25;
constexpr int kRingY = 50; // S5b: the ring's height over the floor, mm (author 2026-12-10: 0 clipped through the floor geometry; 50 right)
constexpr int kNeckR = 2000, kNeckPct = 50, kNeckSpeed = 30; // radius mm (default 2000: author 2026-12-11), damage % of the full bar, creep mm / frame
std::atomic<uint32_t> g_necks{ 0 }; // numbers the neck lasers in the log
// S8.14 (author 2026-12-12): when the floor gives way and the player is NOT on the mark, the ring stays for
// kHazLive game frames (3 s) as a hazard - a player whose root comes within the radius in that time takes the same
// hit (once; the ring is gone with it) - and is drawn for kHazShow frames (3.25 s; the fade itself: Build 3).
constexpr int kHazLive = 180, kHazShow = 195; // game frames (S8.14, author-tested)
constexpr int kFadeFrom = 120; // Build 3: game frames after the floor gives way before the stepped fade starts (author-tested)
struct Neck { bool on; int t0, n; float x, z, y; int drop; }; // y = the floor under the mark (S5b: the ring); drop: tick the floor gave way (0 = not yet)
Neck g_neck = {};
int g_neck_mv = -1, g_neck_fr = 0, g_full_hp = 0, g_neck_ph = -1;
bool g_neck_used = false;
void neck_sound(int n)
{
	if (!bsnd::g_cut)
		bsnd::play(n);
}
void neck_start(const char *why, int fr)
{
	float m[22][40];
	if (!player_bones(m))
		return void(logf("secret neck: laser not started (%s) - no player position", why));
	if (g_neck.on)
		logf("secret neck: laser %d replaced by a new one", g_neck.n);
	g_neck = Neck{ true, g_tickn, int(++g_necks), m[0][28], m[0][30], float(kRingY), 0 };
	logf("secret neck: laser %d (%s, move frame %d) marks the player's spot (%.0f, %.0f) - the floor gives way in %d game frames", g_neck.n, why, fr,
		g_neck.x, g_neck.z, kNeckTimer);
}
void neck_tick_();
void neck_tick() // S5b: + what the ring / beam show (boss::neck_apply)
{
	neck_tick_();
	NeckVis v = {};
	if (g_neck.on)
	{
		v.ring = true, v.beam = g_neck.drop == 0, v.p[0] = g_neck.x, v.p[1] = g_neck.y, v.p[2] = g_neck.z,
		v.scale = float(kNeckR) / neckt::kRingR;
		// Build 3 (author 2026-12-12): the ring stays as it is for kFadeFrom game frames after the floor gives way (2 s),
		// then fades in equal steps until it is gone at kHazShow (3.25 s)
		const int h = g_neck.drop ? g_tickn - g_neck.drop : -1, from = kFadeFrom, show = std::max(kHazLive, kHazShow);
		if (h >= from && show > from)
			v.level = std::clamp(1 + (h - from) * (neckt::kRingFade - 1) / (show - from), 1, neckt::kRingFade - 1);
	}
	g_neck_vis = v;
}
void neck_tick_()
{
	const int ph = phase();
	if (!secret::g_boss_fight)
	{
		if (g_neck.on)
			logf("secret neck: laser %d cancelled (fight over)", g_neck.n);
		g_neck = Neck{}, g_neck_mv = -1, g_full_hp = 0, g_neck_ph = -1;
		return;
	}
	const int hp = health_get(opp());
	if (ph == 4 && g_neck_ph != 4)
		g_full_hp = hp; // the player's full bar = their health at "Fight!"
	g_neck_ph = ph;
	const int mv = cur_id();
	int fr = 0;
	t7::rd(me() + 0x1D4, fr);
	const bool mine = mv == 169 && rules::hers_now();
	if (mine && (g_neck_mv != 169 || fr < g_neck_fr))
		g_neck_used = false; // a new use of 169
	g_neck_mv = mv, g_neck_fr = fr;
	if (mine && !g_neck_used && fr >= kNeckMark)
		g_neck_used = true, neck_start("her move 169", fr);
	if (!g_neck.on)
		return;
	if (!rules::hers_now() || phase() != 4) // 2026-12-23: also at the K.O. (hers_now() stays true then; her hits stop there)
	{
		logf("secret neck: laser %d cancelled (round over)", g_neck.n), g_neck = Neck{};
		return;
	}
	float m[22][40];
	const bool bones = player_bones(m);
	const int t = g_tickn - g_neck.t0;
	const float px = bones ? m[0][28] : g_neck.x, pz = bones ? m[0][30] : g_neck.z;
	if (t <= kNeckCreep && bones) // the mark creeps toward the player, at most kNeckSpeed mm a frame
	{
		const float dx = px - g_neck.x, dz = pz - g_neck.z, d = std::sqrt(dx * dx + dz * dz), v = float(kNeckSpeed);
		if (d > 1e-3f)
		{
			const float k = std::min(1.0f, v / d);
			g_neck.x += dx * k, g_neck.z += dz * k;
		}
		if (t == kNeckCreep)
			logf("secret neck: laser %d - the mark stays at (%.0f, %.0f), the player %.0f mm away", g_neck.n, g_neck.x, g_neck.z,
				std::sqrt((px - g_neck.x) * (px - g_neck.x) + (pz - g_neck.z) * (pz - g_neck.z)));
	}
	const float d = std::sqrt((px - g_neck.x) * (px - g_neck.x) + (pz - g_neck.z) * (pz - g_neck.z));
	if (t < kNeckTimer)
		return;
	const int r = kNeckR, full = std::max(g_full_hp, hp) >> 16;
	const int want = std::max(1, full * kNeckPct / 100);
	const bool first = g_neck.drop == 0;
	if (first)
		g_neck.drop = g_tickn, neck_sound(kSndDrop);
	const int h = g_tickn - g_neck.drop, live = kHazLive, show = std::max(live, kHazShow);
	const bool can = first || h < live; // the hit: at the drop, then while the hazard is live
	bool over = false;
	if (can && bones && d <= float(r))
	{
		if (!g_neck_row)
			logf("secret neck: laser %d - the player is on the mark (%.0f mm) but the hit row is missing", g_neck.n, d), over = true;
		else if (shot_fire(kRowNeck, 0, first ? "neck laser" : "neck ring", want))
		{
			over = true;
			if (first)
				logf("secret neck: laser %d - the floor gives way under the player (%.0f mm from the mark, radius %d) - damage %d (%d %% of %d)", g_neck.n, d, r,
					want, kNeckPct, full);
			else
				logf("secret neck: laser %d - the player steps onto the ring %d game frames after the floor gave way (%.0f mm from the mark, radius "
					"%d) - damage %d (%d %% of %d); the ring is gone", g_neck.n, h, d, r, want, kNeckPct, full);
		}
		else if (first)
			logf("secret neck: laser %d - the player is on the mark (%.0f mm) but the hit could not be fired (a hit still busy) - tried again while the ring is live",
				g_neck.n, d);
	}
	else if (first)
		logf("secret neck: laser %d - the floor gives way, no hit (the player %.0f mm from the mark, radius %d)%s", g_neck.n, d, r,
			live > 0 ? " - the ring stays a hazard" : "");
	if (!over && h == live && live > 0)
		logf("secret neck: laser %d - the ring is no longer a hazard (%d game frames; drawn for %d more)", g_neck.n, live, show - live);
	if (over || h >= show)
		g_neck = Neck{};
}

// ---------------------------------------------------------------- S6: the chest laser (move 165), the hit
// The beam (boss::chest_apply: mouth -> end, each build) is tested every game frame of 165's move frames kChestOn -
// kChestOff against the player's bones, swept from the last frame's beam (4 steps, as the gatling): a bone within
// kChestR mm -> one hit per use: kChestPct % of the player's full bar (2/3 = the original's ~120 of 180; author
// 2026-12-10), unblockable, her reaction 167 (the neck laser's row: a still projectile on the touched bone, damage set
// exactly). Her own short-range hit on 165 / 166 is off (laser_own_hit_off). Once a round: her rows (212 = g_laser).
constexpr int kChestR = 250, kChestPct = 67; // hit width mm around the beam's line, damage % of the full bar (author-tested S6)
std::atomic<uint32_t> g_chests{ 0 }; // numbers the chest lasers in the log
struct ChestUse { bool on, done, prev; int fr, n, first, last, cfr; float pa[3], pb[3], closest; };
ChestUse g_cu = {};
void chest_end(const char *why)
{
	ChestUse &u = g_cu;
	if (u.on)
	{
		if (u.first < 0)
			logf("secret chest: laser %d over (%s) before the beam came on", u.n, why);
		else
			logf("secret chest: laser %d over (%s) - %s, beam frames %d-%d, closest pass %.0f mm at move frame %d", u.n, why, u.done ? "HIT" : "no hit",
				u.first, u.last, u.closest, u.cfr);
	}
	u = ChestUse{};
	boss::g_chest_lock = boss::ChestLock{};
}
void chest_tick()
{
	const int mv = cur_id();
	int fr = 0;
	t7::rd(me() + 0x1D4, fr);
	ChestUse &u = g_cu;
	if (!secret::g_boss_fight || mv != 165 || !rules::hers_now())
	{
		if (u.on)
			chest_end(mv != 165 ? "move over" : "round over");
		boss::g_chest_lock = boss::ChestLock{};
		return;
	}
	if (u.on && fr < u.fr)
		chest_end("a new use");
	if (!u.on)
	{
		u = ChestUse{};
		u.on = true, u.n = int(++g_chests), u.closest = 1e9f, u.cfr = -1, u.first = -1, u.last = -1;
		logf("secret chest: laser %d - her move 165 (move frame %d)", u.n, fr);
	}
	u.fr = fr;
	if (!boss::g_chest_lock.on && fr >= boss::kChestLock && fr <= kChestOff)
	{
		float pm[22][40];
		if (player_bones(pm))
		{
			boss::g_chest_lock = boss::ChestLock{ true, { pm[0][28], pm[0][30] } };
			const ChestBeam &b = g_chest;
			logf("secret chest: laser %d locks on the player's spot (%.0f, %.0f) at move frame %d, %.0f mm from the mouth", u.n, pm[0][28], pm[0][30], fr,
				std::sqrt((pm[0][28] - b.p[0]) * (pm[0][28] - b.p[0]) + (pm[0][30] - b.p[2]) * (pm[0][30] - b.p[2])));
		}
	}
	if (fr < kChestOn || fr > kChestOff || u.done)
		return;
	const bool late = boss::g_chest_late.ok && boss::g_chest_late.mv == 165 && std::abs(boss::g_chest_late.fr - fr) <= 2;
	const ChestBeam c = late ? boss::g_chest_late : g_chest;
	if (!c.ok || c.mv != 165)
		return;
	if (u.first < 0)
	{
		u.first = fr;
		logf("secret chest: laser %d beam on (move frame %d) - mouth (%.0f, %.0f, %.0f), %.0f deg below level, meets the floor %d mm from her", u.n, fr,
			c.p[0], c.p[1], c.p[2], std::asin(std::clamp(-c.d[1], -1.0f, 1.0f)) * 57.29578f, boss::g_chest_floor.load());
	}
	u.last = fr;
	float m[22][40];
	if (player_bones(m))
	{
		float best = 1e9f;
		int bone = -1;
		for (int st = u.prev ? 1 : 4; st <= 4; ++st) // the sweep since the last frame, in 4 steps
		{
			const float t = st / 4.0f;
			float a[3], b[3];
			for (int i = 0; i < 3; ++i)
				a[i] = u.prev ? u.pa[i] + (c.p[i] - u.pa[i]) * t : c.p[i], b[i] = u.prev ? u.pb[i] + (c.e[i] - u.pb[i]) * t : c.e[i];
			for (int i = 0; i < 22; ++i)
				if (const float d = seg_dist(&m[i][28], a, b); d < best)
					best = d, bone = i;
		}
		if (best < u.closest)
			u.closest = best, u.cfr = fr;
		const int r = kChestR;
		if (bone >= 0 && best < float(r))
		{
			const int full = std::max(g_full_hp, health_get(opp())) >> 16, want = std::max(1, full * kChestPct / 100);
			if (!g_neck_row)
				logf("secret chest: laser %d touches the player but the hit row is missing", u.n), u.done = true;
			else if (shot_fire(kRowNeck, bone, "chest laser", want))
				u.done = true,
				logf("secret chest: laser %d hits the player at move frame %d (bone %d, %.0f mm off the line, width %d) - damage %d (%d %% of %d)", u.n, fr, bone,
					best, r, want, kChestPct, full);
		}
	}
	memcpy(u.pa, c.p, sizeof u.pa), memcpy(u.pb, c.e, sizeof u.pb), u.prev = true;
}

void tick()
{
	if (!secret::g_boss_fight)
		g_pfloor = 1e9f, g_fl_seen = g_fl_bad = g_fl_ok = g_fl_n = 0; // a new fight learns its floor again
	++g_tickn;
	rockets_tick();
	shot_tick(); // first: a hit it registers this tick is not taken for her own hit by spin_tick
	gatling_tick();
	spin_tick();
	shells_tick();
	neck_tick(); // S5a
	chest_tick(); // S6
	if (g_watch > 0 && --g_watch >= 0)
	{
		const int hp = health_get(opp());
		int mv = -1;
		t7::rd(opp() + 0x350, mv);
		if (hp != g_hp0)
			logf("secret proj: the player's health %d -> %d (move %d)", g_hp0 >> 16, hp >> 16, mv), g_watch = 0;
		else if (!g_watch)
			logf("secret proj: no damage within 2 s (player move %d)", mv);
	}
}
} // namespace proj


// ---------------------------------------------------------------- S2.2: hide / show a piece of her model
// Unreal's own bone hide (USkinnedMeshComponent, natives registered at exe+0x188C070): HideBoneByName exe+0x1431B40 /
// UnHideBoneByName 0x143F080 / IsBoneHiddenByName 0x1433910 (component, FName by value, [EPhysBodyOp 0 = none]); a
// hidden bone collapses every vertex skinned to it and its children. Her parts sit on still bones that ride their
// carrier (tools/w6m/m3_build.py REBIND; since S2.4 the fists ride L_Index3 / R_Index3). Her component is found through Unreal's
// object array (FUObjectArray exe+0x3693550: items at +0x10, count at +0x1C, 24 bytes each, object first) by its mesh
// (USkinnedMeshComponent::SkeletalMesh at +0x6C8, read by GetBoneIndex 0x142BFB0; the master pose component's weak
// pointer at +0x6D0, the bone visibility states at +0x790 / +0x798). Names are FNames made by exe+0x867350 in FIND
// mode (nothing is added to the game's name table). Game thread only: requests are queued and run in frame().
namespace parts
{
// S3a (2026-12-09): the hand state on her model. Pieces [right fist, left fist, right gun, left gun] (S2.4 / S3a
// finger bones). A fist shows while its hand is on; once fired (her own move event, rules::g_hand - 153 left / 154
// right at move frame 103) the fist is hidden and its gun shown; hands come back at the next round's call. Hidden
// through the bone data (fists_apply, g_hide_want) since the crash fix.
bool fired(int side) // side 0 right, 1 left
{
	return rules::g_hand_gone[side == 0 ? 1 : 0] != 0;
}
int g_logged = -1;
void tick()
{
	if (!secret::g_boss_fight || !secret::model::g_at)
		return void(g_logged = -1);
	if (phase() == 3) // S3a fix (author 2026-12-09): the next round's call - her hands are back from here (the AI's
		rules::g_hand_gone[0] = 0, rules::g_hand_gone[1] = 0; // round_reset() only runs at "Fight!", phase 4)
	int want = 0; // bit per piece: hidden
	for (int sd = 0; sd < 2; ++sd)
		want |= fired(sd) ? (g_fly[sd].on ? 0 : 1 << sd) : 1 << (2 + sd); // a fired fist shows while it flies
	g_hide_want = want;
	if (want != g_logged)
		logf("secret parts: right %s, left %s (hidden mask %d)", fired(0) ? "gun" : "fist", fired(1) ? "gun" : "fist", want), g_logged = want;
}
} // namespace parts

// ---------------------------------------------------------------- game thread, once a frame (gbmenu.hpp native_tick)
void frame()
{
	if (g_set) // S8.2: the front-foot hit points
	{
		pts::apply(g_set);
	}
	parts::tick();
	proj::tick();
	// the real boss fight
	if (secret::g_boss_fight && offline_fight())
	{
		const int side = secret::g_cpu_side, ph = phase();
		if (g_who != 2)
		{
			g_ai = false, g_armour = false, g_who = 2, g_side = side, g_set = 0, g_edge = Edge{}, bsnd::g_cut = false;
			logf("secret: the machine takes P%d", side + 1);
		}
		if (g_file_state == 0)
		{
			g_file_state = tkm::parse(g_dir + L"machine\\machine_moveset.bin", g_file, "secret") ? 1 : -1;
			if (g_file_state > 0)
				prepare(g_file.G, "secret");
			if (g_file_state > 0)
				proj::install(g_file); // S2.3: her projectile rows
			if (g_file_state > 0)
				if (const uint64_t c = cameras())
					g_file.mota[8] = g_file.mota[9] = c; // her scene cameras: both camera banks (+0x14A0 / +0x14A8)
		}
		uint64_t cur = 0;
		if (g_file_state > 0 && (ph == 1 || ph == 3 || ph == 4) && t7::rd(me() + 0x1520, cur) && cur && cur != g_file.G)
		{
			const bool first = g_set == 0;
			if (tkm::attach(g_file, me(), "secret"))
			{
				g_set = g_file.G;
				logf("secret: her moveset is on P%d (%s, battle phase %d)", g_side.load() + 1, first ? "the match starts" : "the game had put its own back", ph);
				ai_set(true);
			}
		}
	}
	if (g_who == 2 && secret::g_boss_fight)
	{
		timer_tick();
		warmup::g_mats_post = &mats_post;
		warmup::g_mats_pre = &mats_pre; // her bone lengths (checks its own conditions every call)
	}
	else if (g_who == 2)
	{
		logf("secret: the machine fight is over - her rules off");
		player_voices(false); // never into a later fight
		g_ai = false, g_armour = false, g_who = 0, g_side = -1, g_set = 0, g_edge = Edge{};
	}
	if (g_music && !secret::g_boss_fight && !secret::g_after_boss)
		music_off("the machine fight's screens are left");
	ai_tick();
	// her sounds follow her current move and its timer whenever she is on her file
	{
		int tfr = 0;
		const bool here = ours() && t7::rd(me() + 0x1D4, tfr);
		bsnd::tick(g_dir, here ? cur_id() : -1, tfr);
		rules::events_tick(g_dir, here ? cur_id() : -1, tfr); // S1: hand / laser flags from her move events
	}
	// S1: the evaluator's redirect only while she is on (the boss fight or the bench); her rules or the old table
	rules::hook(g_who != 0 && g_set != 0);
	rules::mode_tick();
}

// main.cpp mods_tick, per fighter per frame (offline battles): full armour, the Rage Art rule, the K.O. rule
void fighter(uintptr_t p, int idx)
{
	// B3b (author's test 2026-12-07: the front-leg pieces on Head / the hands vanished, the toe talons stayed): the game
	// redoes the hands' locals (and maybe the head's) after our last pass and before Unreal reads (probe M4g); the
	// fighter update comes in that window (M4d "Fighter update" changed what is drawn) - so our pass runs once more here
	if (g_have && idx == g_side && g_last)
		g_in_late = true, mats_post(idx, g_last), g_in_late = false;
	static bool was = false;
	static int32_t last_hp = -1, before = -1;
	if (idx != side())
		return;
	const bool on = g_armour && offline_fight();
	auto b = [p](uint32_t off) -> volatile uint8_t & { return *reinterpret_cast<volatile uint8_t *>(p + off); };
	if (!on)
	{
		if (was)
			b(0xCE9) = 0, b(0x6C0) = 0, b(0x6C8) = 0, b(0x6C9) = 0, b(0x6CA) = 0, logf("secret: P%d full armour off", idx + 1);
		was = false, last_hp = -1, before = -1;
		return;
	}
	if (!was)
		logf("secret: P%d full armour ON (lows, unblockables and throws too)", idx + 1);
	was = true;
	b(0xCE9) = 1, b(0x6C0) = 1, b(0x6C1) = 0;
	// a hit that would K.O. is never absorbed unless bit 12 of defender +0xC40 (the research notes 17.3): with it the last hit is
	// absorbed like the others (no reaction, no push) and leaves her at exactly 1 point - then we set 0 = the K.O.
	*reinterpret_cast<volatile uint32_t *>(p + 0xC40) |= 0x1000;
	{
		const int32_t now = health_get(p);
		const int ph = phase();
		if ((ph == 4 || ph == 21) && now == 65536 && before > 65536)
			health_set(p, 0), logf("secret: the hit that would K.O. her was absorbed (health %.1f -> 1) - health set to 0", before / 65536.0);
		if (g_ko_now.exchange(false))
		{
			if (ph == 4)
				health_set(p, 0), logf("secret: dev - K.O. her this round (health %.1f -> 0)", now / 65536.0);
			else
				logf("secret: dev - K.O. her: only while the fight is on (battle phase %d)", ph);
		}
		before = health_get(p);
	}
	static int ra_frames = 0;
	const uintptr_t o = opp();
	{ // a Rage Art does not pierce her armour
		int32_t ra = 0, m1 = -1;
		if (t7::rd(o + 0x6A8, ra) && ra != 0)
		{
			if (ra_frames <= 0)
				t7::rd(o + 0x350, m1), logf("secret: the player's armour-piercing mark (+0x6A8 = %d, move %d) cleared - a Rage Art?", ra, m1);
			*reinterpret_cast<volatile int32_t *>(o + 0x6A8) = 0;
			ra_frames = 90;
		}
	}
	*reinterpret_cast<volatile int32_t *>(p + 0x6C4) = ra_frames > 0 ? 0 : 100;
	if (ra_frames > 0)
		--ra_frames;
	b(0x6C8) = 1, b(0x6C9) = 1, b(0x6CA) = 1; // throws, lows, unblockables absorbed too
	const int32_t hp = health_get(p);
	if (last_hp >= 0 && hp < last_hp)
	{
		int m1 = -1, m2 = -1;
		uint8_t armoured = 0, thrown = 0;
		t7::rd(o + 0x350, m1), t7::rd(p + 0x350, m2), t7::rd(o + 0x43D, armoured), t7::rd(p + 0x6CC, thrown);
		logf("secret: armoured P%d lost %d (health %d); her move %d, the player's %d, 'my hit was armoured' %d, throw mark %d", idx + 1, last_hp - hp, hp, m2,
			m1, int(armoured), int(thrown));
	}
	last_hp = hp;
}

// main.cpp decode_hook: her fighter gets no inputs while her AI runs (the Ghost AI brain / the game's CPU / the dummy)
void input(int idx, uint32_t &held, uint32_t &pressed)
{
	if (owns(idx))
	{
		held = pressed = 0;
		// S1.6: the direction our walk model holds for her (facing-relative, as the Ghost AI presses it)
		static int was = 0;
		const int d = rules::g_walk_dir.load();
		if (d)
			held = d > 0 ? ghost::F : ghost::B, pressed = was == d ? 0u : held;
		was = d;
	}
	// her lose pose (phase 8, before the player's own win pose): no press may skip it. Author's test 2026-12-07: phase 8
	// ended 2.5 s in (lose pose cut, no win pose / You Win) with no button pressed on purpose - the first press each
	// side makes in phase 8 is logged to find the cause
	if (g_who == 2 && secret::g_boss_fight && phase() == 8)
	{
		static int logged[2] = {}, last_fight = -1;
		if (last_fight != int(g_lose != 0))
			logged[0] = logged[1] = 0, last_fight = int(g_lose != 0);
		if ((held || pressed) && idx >= 0 && idx < 2 && logged[idx] < 3)
			++logged[idx], logf("secret ai: P%d input in phase 8 (held %X, pressed %X, her lose stage %d)%s", idx + 1, held, pressed, g_lose,
				g_lose == 1 ? " - not passed on" : "");
		if (g_lose == 1)
			held = pressed = 0;
	}
}

} // namespace boss
