// v2.0 W7 Mokujin, research step (2026-12-20; DEVELOPMENT BUILD ONLY): a fighter plays ANOTHER character's moveset, read from
// that character's own loose files on disk, picked at random at every round's call. Offline fights only.
//
// Facts (static, the research notes (docs/research) "Mokujin"): the game's own loader (0x2C90C0) reads three loose files per fighter -
// Content/Binary/mothead/bin/<code>mot.bin (the moveset = MovesetInfo + its embedded animations), mask/<code>rotsm.arc (6 MOTA blocks,
// block 0 = the character's own animations) and mask/common.arc (1711 shared animations). Its finisher 0x714F40 (mot, arc, common)
// relocates the moveset in place and resolves every move's animation: bit 0x4000 -> arc block 0, bit 0x8000 -> common.arc, else the
// embedded list. No global state. MOTAs are big-endian on disk; 0x7490D0 converts one in place, once (flag +0x11). Every character's
// animations are in these three files (checked for all 56: the "(DVD)" ones are common.arc) - the paks are not involved.
// Then tkm::attach (the machine's fight) puts the moveset on the fighter.
// 2026-12-22 (author's go): BOTH BUILDS, shown only once unlocked (sel::unlocked = progress.txt mokujin_unlocked, Ghost Tournament reward 15);
// the F1 test rows stay dev only; the public log keeps the short lines (MK_DLOG = development only).
#pragma once

namespace moku {
#ifdef T7_PUBLIC
#define MK_DLOG(...) ((void)0) // the detail lines (skeleton, weapons, missiles, effects, number, names, model): development only
#else
#define MK_DLOG(...) logf(__VA_ARGS__)
#endif

constexpr uintptr_t kFinish = 0x714F40, kConvert = 0x7490D0, kCodes = 0x3438470;
constexpr int kChars = 57;
std::atomic<int> g_side{ -1 };     // dev F1: -1 off, 0 P1, 1 P2 - the TEST on any fighter (M1 2026-12-21: off again, the real Mokujin is picked on his cell)
std::atomic<bool> g_act[2]{ false, false }; // M1b: the sides Mokujin plays this frame (the real picks, else the dev test; set by tick)
bool any_act() { return g_act[0].load() || g_act[1].load(); }
std::atomic<bool> g_next{ false }; // dev F1: another character now (also in Practice)
std::atomic<int> g_force{ -1 };    // dev F1: this character every time (-1 = random). (Yoshimitsu by default for the sword tests 2026-12-22, back to random)
std::atomic<bool> g_force_later{ false }; // dev F1 (2026-12-22 sword test; off again): the chosen one only from round 2 - round 1 stays random

struct Loaded
{
	int ch = -1;
	std::vector<uint8_t> mot, arc; // never resized once prepared (the moveset points into both)
	tkm::Set set;
	uint64_t pick = 0;
};
std::vector<std::unique_ptr<Loaded>> g_sets;
std::vector<uint8_t> g_common;
Loaded *g_cur[2] = {}; // M1b (author 2026-12-22: two Mokujins in VS): each side its own copy
uint64_t g_picks = 0;
int g_last_ph = -1;
bool g_round1 = false; // the intro's pick plays round 1 too


// not: Devil Kazumi (27), the Tekken Force soldier (38), Kid Kazuya (39), Jack-4 (40), Young Heihachi (41), the dummy (42)
bool eligible(int ch) { return ch >= 0 && ch < kChars && ch != 27 && !(ch >= 38 && ch <= 42); }

const char *display_name(int ch)
{
	static const char *const k[kChars] = { "Paul", "Law", "King", "Yoshimitsu", "Hwoarang", "Xiaoyu", "Jin", "Bryan", "Heihachi",
		"Kazuya", "Steve", "Jack-7", "Asuka", "Devil Jin", "Feng", "Lili", "Dragunov", "Leo", "Lars", "Alisa", "Claudio", "Katarina",
		"Lucky Chloe", "Shaheen", "Josie", "Gigas", "Kazumi", "Devil Kazumi", "Nina", "Master Raven", "Lee", "Bob", "Akuma", "Kuma",
		"Panda", "Eddy", "Eliza", "Miguel", "(soldier)", "Kid Kazuya", "Jack-4", "Young Heihachi", "(dummy)", "Geese", "Noctis",
		"Anna", "Lei", "Armor King", "Marduk", "Julia", "Negan", "Zafina", "Ganryu", "Leroy", "Fahkumram", "Kunimitsu", "Lidia" };
	return ch >= 0 && ch < kChars ? k[ch] : "?";
}
// the eligible characters in name order (the F1 chooser)
const std::vector<int> &eligible_ids()
{
	static std::vector<int> v;
	if (v.empty())
	{
		for (int ch = 0; ch < kChars; ++ch)
			if (eligible(ch))
				v.push_back(ch);
		std::sort(v.begin(), v.end(), [](int a, int b) { return strcmp(display_name(a), display_name(b)) < 0; });
	}
	return v;
}

std::string code(int ch)
{
	uint64_t p = 0;
	char c[8] = {};
	if (ch < 0 || ch >= kChars || !t7::rd(t7::exe_base() + kCodes + size_t(ch) * 8, p) || !p || !t7::safe_copy(c, p, 7))
		return {};
	std::string s(c);
	for (char &x : s)
		x = char(tolower(uint8_t(x)));
	return s;
}

// v2.0c: a character's files come through the game's own file manager (gamefile.hpp: inside tkdata.bin on a normal install;
// up to v2.0c the loose files were opened, which only an unpacked install has - normal installs had no copies). Game thread:
// never waits - a read still running = nullptr with *pending (the caller tries again next frame); prefetch() asks ahead.
const std::string kMothead = "Binary/mothead/", kCommon = "Binary/mothead/mask/common.arc";
bool waiting(int st) { return st == gfile::kNone || st == gfile::kLoading; }
// starts the reads of a character's files (moveset, animations, skeleton), so they are there when the pick comes
void prefetch(int ch)
{
	const std::string c = code(ch);
	if (c.empty())
		return;
	gfile::status(kCommon);
	gfile::status(kMothead + "bin/" + c + "mot.bin"), gfile::status(kMothead + "mask/" + c + "rotsm.arc");
	gfile::status(kMothead + "nua/" + c + ".vbn"), gfile::status(kMothead + "nua/" + c + ".nhb");
}
// a planned copy that will not come after all: its read files are let go (the shared common.arc stays)
void unfetch(int ch)
{
	const std::string c = code(ch);
	if (c.empty())
		return;
	gfile::forget(kMothead + "bin/" + c + "mot.bin"), gfile::forget(kMothead + "mask/" + c + "rotsm.arc");
	gfile::forget(kMothead + "nua/" + c + ".vbn"), gfile::forget(kMothead + "nua/" + c + ".nhb");
}

bool is_mota(const std::vector<uint8_t> &b, size_t at) { return at + 0x14 <= b.size() && memcmp(b.data() + at, "MOTA", 4) == 0; }

// the game's finisher and converter, guarded (no C++ objects here)
bool finish_guarded(void *mot, void *arc, void *common)
{
	__try
	{
		gb::fn<void(__fastcall *)(void *, void *, void *)>(kFinish)(mot, arc, common);
		uint64_t *list = reinterpret_cast<uint64_t *>(static_cast<uint8_t *>(mot) + 0x280);
		for (int i = 0; i < 12; ++i)
			if (list[i] && memcmp(reinterpret_cast<void *>(list[i]), "MOTA", 4) == 0)
				gb::fn<bool(__fastcall *)(void *)>(kConvert)(reinterpret_cast<void *>(list[i]));
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}
}

Loaded *load(int ch, bool *pending = nullptr)
{
	for (auto &l : g_sets)
		if (l->ch == ch)
			return l.get();
	const ULONGLONG t0 = GetTickCount64();
	const std::string c = code(ch);
	const std::string fmot = kMothead + "bin/" + c + "mot.bin", farc = kMothead + "mask/" + c + "rotsm.arc";
	if (!c.empty() && ((g_common.empty() && waiting(gfile::status(kCommon))) || waiting(gfile::status(fmot)) || waiting(gfile::status(farc))))
	{
		if (pending)
			*pending = true;
		return nullptr; // the game is still reading them
	}
	static std::set<std::string> told; // a failure is logged once (the pick is tried again every frame)
	if (g_common.empty() && (!gfile::take(kCommon, g_common) || !is_mota(g_common, 0)))
		return told.insert(kCommon).second ? logf("moku: mask\\common.arc could not be read") : void(), g_common.clear(), nullptr;
	auto l = std::make_unique<Loaded>();
	l->ch = ch;
	if (c.empty() || !gfile::take(fmot, l->mot) || !gfile::take(farc, l->arc))
		return told.insert(c).second ? logf("moku: %s's files could not be read", c.c_str()) : void(), nullptr;
	auto &m = l->mot;
	uint32_t n_arc = 0;
	memcpy(&n_arc, l->arc.data(), 4);
	bool arc_ok = n_arc == 6 && l->arc.size() >= 4 + 6 * 8;
	for (uint32_t i = 0; arc_ok && i < 6; ++i)
	{
		uint32_t off = 0;
		memcpy(&off, l->arc.data() + 4 + 8 * i, 4);
		arc_ok = is_mota(l->arc, off);
	}
	if (m.size() < 0x400 || m[0] || m[1] || m[2] || !arc_ok)
		return logf("moku: %s's files are not as expected (moveset %zu bytes, arc ok %d) - not used", c.c_str(), m.size(), int(arc_ok)), nullptr;
	if (!finish_guarded(m.data(), l->arc.data(), g_common.data()))
		return logf("moku: the game's finisher faulted on %s's moveset - not used", c.c_str()), nullptr;
	tkm::Set &s = l->set;
	const uint64_t G = uint64_t(m.data());
	s.m = m.data(), s.size = m.size(), s.G = G;
	for (int t = 0; t < tkm::kTables; ++t)
		s.at[t] = *reinterpret_cast<uint64_t *>(G + 0x150 + 16 * t), s.cnt[t] = *reinterpret_cast<uint64_t *>(G + 0x158 + 16 * t);
	s.mota_at = G + 0x280;
	for (int i = 0; i < 13; ++i)
		s.mota[i] = *reinterpret_cast<uint64_t *>(G + 0x280 + 8 * i);
	s.char_id = uint32_t(ch);
	for (uint64_t i = 0; i < s.cnt[tkm::kReq]; ++i)
	{
		uint32_t *r = reinterpret_cast<uint32_t *>(s.at[tkm::kReq] + i * 8);
		if (r[0] == tkm::kCondCharId)
			s.char_reqs.push_back({ r, r[1] == uint32_t(ch) });
	}
	// probe 10 (author 2026-12-21): Leroy's dog never comes and never hits on the copy. His move Nb_Dog00 (2+3) launches projectile 7
	// (the dog; Leroy's moveset has 9 projectiles, everyone's common ones are 0-6) with extraprop 0x820B = 7 at frame 99; that entry
	// gets a frame the move never reaches. (0x820B = "spawn projectile N": the item moves Co_I* use 1-6.)
	if (c == "nsb")
	{
		int n = 0;
		for (uint64_t i = 0; i < s.cnt[tkm::kExtra]; ++i)
		{
			uint32_t *e = reinterpret_cast<uint32_t *>(s.at[tkm::kExtra] + i * 12);
			if (e[1] == 0x820B && (e[2] == 7 || e[2] == 8))
				e[0] = 30000, ++n;
		}
		MK_DLOG("moku: nsb - %d dog launch(es) switched off (extraprop 0x820B = 7 / 8)", n);
	}
	MK_DLOG("moku: %s (char %d) read and prepared in %llu ms - %llu moves, %zu char-id requirements, %.1f MB", c.c_str(), ch,
		GetTickCount64() - t0, s.cnt[tkm::kMove], s.char_reqs.size(), (m.size() + l->arc.size()) / 1048576.0);
	l->pick = g_picks + 1; // = the pick it is read for (never dropped below)
	Loaded *const out = l.get();
	g_sets.push_back(std::move(l));
	// (2026-12-20 author test: freeing one during a fight crashed the game in the MOTA converter - the game keeps pointers into a
	// moveset it played; they are now freed only between fights, tick())
	return out;
}

// probe 11: warmup.hpp asks whose warmups this side plays - the copied character's, once this frame's pick is on the fighter
int warmup_char(int idx)
{
	if (idx < 0 || idx > 1 || !g_act[idx].load() || secret::g_boss_fight || !boss::offline_fight() || !g_cur[idx])
		return -1;
	const Loaded *g_cur = moku::g_cur[idx];
	if (g_last_ph != boss::phase())
		return -2; // the tick has not seen this phase yet (a round's pick may come this frame)
	uint64_t cur = 0;
	if (!t7::rd(boss::fighter_at(idx) + 0x1520, cur) || cur != g_cur->set.G)
		return -2;
	// (M1 fix 2026-12-22: the attach now hands over with the stance's number at once, so the move playing must be one of the copy's -
	// the frame of the attach still plays the old moveset's stance)
	uint64_t mv = 0;
	const tkm::Set &s = g_cur->set;
	if (!t7::rd(boss::fighter_at(idx) + 0x218, mv) || mv < s.at[tkm::kMove] || mv >= s.at[tkm::kMove] + s.cnt[tkm::kMove] * 0xB0)
		return -2;
	return g_cur->ch;
}

// v2.0c: the files come through the game's file manager, which needs some frames - so each side's NEXT copy is chosen one pick
// early (g_ahead, its reads started at once: prefetch) and a pick whose files are still being read is kept (g_wait) and
// tried again; the moments of the picks stay as they were
int g_ahead[2] = { -1, -1 }, g_wait[2] = { -1, -1 };
bool free_for(int side, int ch) // never the side's current copy, never the other side's (two Mokujins: no shared moveset)
{
	return eligible(ch) && (!g_cur[side] || ch != g_cur[side]->ch) && (!g_cur[side ^ 1] || ch != g_cur[side ^ 1]->ch);
}
int choose(int side)
{
	static uint32_t seed = uint32_t(GetTickCount64());
	int list[kChars], n = 0;
	for (int ch = 0; ch < kChars; ++ch)
		if (free_for(side, ch))
			list[n++] = ch;
	seed = seed * 1664525u + 1013904223u;
	return n ? list[(seed >> 8) % uint32_t(n)] : -1;
}
// the side's next copy chosen and its files asked for (none chosen yet, or the chosen one no longer free)
void plan_ahead(int side)
{
	if (g_ahead[side] >= 0 && !free_for(side, g_ahead[side]))
		unfetch(g_ahead[side]), g_ahead[side] = -1;
	if (g_ahead[side] < 0)
		g_ahead[side] = choose(side);
	if (g_ahead[side] >= 0)
		prefetch(g_ahead[side]);
}
int pick_char(int side)
{
	if (const int f = g_force.load(); eligible(f) && !(g_force_later.load() && g_round1))
		return f;
	if (g_wait[side] >= 0 && free_for(side, g_wait[side]))
		return g_wait[side];
	plan_ahead(side);
	const int ch = g_ahead[side];
	g_ahead[side] = -1;
	return ch;
}

// ---------------------------------------------------------------- live probe 2 (2026-12-20): the copied character's EFFECT MANAGER
// the research notes "Character effects and projectiles": every character has Effect/TK75/Character/<code>/BP_<Code>EffectManager (its particle
// effects: charge / flash / aura / Rage Art, Kunimitsu's kunai). The fighter pawn (BP_Character_<CODE>_C, PlayerNumber +0x3E0) holds its
// manager at +0x3F0; a second object lists both managers (TArray +0x528, count +0x530 = 2). Probe: load the copied character's manager class
// (StaticLoadObject 0x93DE20), spawn one (UGameplayStatics::BeginDeferredActorSpawnFromClass 0x14B0030 + FinishSpawningActor 0x14B8310) and
// put it in both places. Game thread only (tick). Unreal's object array exe+0x3693550 (items +0x10, count +0x1C, 24 bytes each); names
// exe+0x368AF60 (chunks of 16384 entries, text at entry +0x10); object class +0x10, name +0x18, outer +0x20.
namespace ue {
constexpr uintptr_t kObjects = 0x3693550, kNames = 0x368AF60, kStaticLoad = 0x93DE20, kBeginSpawn = 0x14B0030, kFinishSpawn = 0x14B8310;
std::string name(int i)
{
	uint64_t tbl = 0, chunk = 0, e = 0;
	char b[72] = {};
	if (i <= 0 || !t7::rd(t7::exe_base() + kNames, tbl) || !tbl || !t7::rd(tbl + uint64_t(i >> 14) * 8, chunk) || !chunk ||
		!t7::rd(chunk + uint64_t(i & 0x3FFF) * 8, e) || !e || !t7::safe_copy(b, e + 0x10, 71))
		return {};
	return b;
}
uint64_t q(uintptr_t a) { uint64_t v = 0; t7::rd(a, v); return v; }
std::string oname(uintptr_t o) { int i = 0; return o && t7::rd(o + 0x18, i) ? name(i) : std::string(); }
std::string cname(uintptr_t o) { return o ? oname(q(o + 0x10)) : std::string(); }
template <class F> void each(F f)
{
	const uint64_t items = q(t7::exe_base() + kObjects + 0x10);
	int n = 0;
	t7::rd(t7::exe_base() + kObjects + 0x1C, n);
	for (int i = 0; items && i < n; ++i)
		if (const uint64_t o = q(items + uint64_t(i) * 24))
			f(uintptr_t(o));
}
// the object is still in GObjects at its own index and not pending kill (a new fight / level frees the old pawns' pieces)
bool alive(uintptr_t o)
{
	int idx = -1, flags = 0, n = 0;
	const uint64_t items = q(t7::exe_base() + kObjects + 0x10);
	t7::rd(t7::exe_base() + kObjects + 0x1C, n);
	return o && items && t7::rd(o + 0xC, idx) && idx >= 0 && idx < n && q(items + uint64_t(idx) * 24) == o &&
		t7::rd(items + uint64_t(idx) * 24 + 8, flags) && !(flags & (1 << 29));
}
} // namespace ue

std::atomic<bool> g_fx{ true }; // dev F1: copy the effects too (probe)
// the exact asset names (the paks' spelling)
const char *fx_asset(const std::string &c)
{
	static const char *const k[] = { "BP_akiEffectManager", "BP_annEffectManager", "BP_arbEffectManager", "BP_AsaEffectManager", "BP_AskEffectManager",
		"BP_bobEffectManager", "BP_bryEffectManager", "BP_crzEffectManager", "BP_dncEffectManager", "BP_DraEffectManager", "BP_dvjEffectManager",
		"BP_eddEffectManager", "BP_elzEffectManager", "BP_FenEffectManager", "BP_frvEffectManager", "BP_ganEffectManager", "BP_HeiEffectManager",
		"BP_HwoEffectManager", "BP_itaEffectManager", "BP_jacEffectManager", "BP_jinEffectManager", "BP_julEffectManager", "BP_KazEffectManager",
		"BP_kinEffectManager", "BP_knmEffectManager", "BP_kumEffectManager", "BP_kzmEffectManager", "BP_LarEffectManager", "BP_LawEffectManager",
		"BP_leeEffectManager", "BP_leiEffectManager", "BP_LeoEffectManager", "BP_LilEffectManager", "BP_LtnEffectManager", "BP_marEffectManager",
		"BP_migEffectManager", "BP_mrxEffectManager", "BP_mryEffectManager", "BP_mrzEffectManager", "BP_mutEffectManager", "BP_ninEffectManager",
		"BP_nsaEffectManager", "BP_nsbEffectManager", "BP_nscEffectManager", "BP_nsdEffectManager", "BP_panEffectManager", "BP_PauEffectManager",
		"BP_SteEffectManager", "BP_XiaEffectManager", "BP_yosEffectManager", "BP_zafEffectManager" };
	for (const char *a : k)
		if (_strnicmp(a + 3, c.c_str(), 3) == 0)
			return a;
	return nullptr;
}
struct alignas(16) Xform { float rot[4] = { 0, 0, 0, 1 }, pos[4] = { 0, 0, 0, 0 }, scale[4] = { 1, 1, 1, 0 }; };
uintptr_t g_fx_world[2] = {};             // per side (M1b): the pawn the cache belongs to (a new fight = new pawns)
std::map<int, uintptr_t> g_fx_spawned[2]; // char -> our manager in this fight, per side
uintptr_t g_fx_own[2] = {};               // the fighter's own manager (put back when it copies its own character)

uintptr_t load_guarded(uintptr_t cls_cls, const wchar_t *path)
{
	__try { return gb::fn<uintptr_t(__fastcall *)(uintptr_t, uintptr_t, const wchar_t *, const wchar_t *, uint32_t, uintptr_t, uint8_t)>(ue::kStaticLoad)(cls_cls, 0, path, nullptr, 0, 0, 1); }
	__except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
// probe 9 result: our spawned manager's native effect maps (+0x3A0.. / +0x440..) stay empty - the game builds them with
// TekkenCharacterEffectManager::ConstructEffectsMaps when it makes a fighter's manager; without them SpawnBone finds no effect
// (Devil Jin's beam: 0 emitters on the copy, 2 on the real one). Called once on every manager we spawn.
bool pe_guarded(uintptr_t obj, uintptr_t fn, void *parms)
{
	__try
	{
		reinterpret_cast<void(__fastcall *)(uintptr_t, uintptr_t, void *)>(*reinterpret_cast<uint64_t *>(*reinterpret_cast<uint64_t *>(obj) + 0x1B8))(obj, fn, parms);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void construct_maps(uintptr_t m)
{
	uintptr_t fn = 0;
	for (uintptr_t c = uintptr_t(ue::q(m + 0x10)); c && !fn; c = uintptr_t(ue::q(c + 0x30)))
		for (uintptr_t f = uintptr_t(ue::q(c + 0x38)); f && !fn; f = uintptr_t(ue::q(f + 0x28)))
			if (ue::oname(f) == "ConstructEffectsMaps")
				fn = f;
	int before = 0, after = 0;
	t7::rd(m + 0x3A8, before);
	alignas(16) uint8_t p[0x10] = {};
	const bool ok = fn && pe_guarded(m, fn, p);
	t7::rd(m + 0x3A8, after);
	MK_DLOG("moku fx: ConstructEffectsMaps on %s: %s (map +0x3A8 %d -> %d)", ue::oname(m).c_str(), !fn ? "missing" : ok ? "called" : "FAILED", before, after);
}
uintptr_t spawn_guarded(uintptr_t ctx, uintptr_t cls)
{
	__try
	{
		Xform t;
		const uintptr_t a = gb::fn<uintptr_t(__fastcall *)(uintptr_t, uintptr_t, const Xform *, uint8_t, uintptr_t)>(ue::kBeginSpawn)(ctx, cls, &t, 1, 0);
		if (a)
			gb::fn<uintptr_t(__fastcall *)(uintptr_t, const Xform *)>(ue::kFinishSpawn)(a, &t);
		return a;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

uintptr_t spawn_xf(uintptr_t ctx, uintptr_t cls, const Xform &t)
{
	__try
	{
		const uintptr_t a = gb::fn<uintptr_t(__fastcall *)(uintptr_t, uintptr_t, const Xform *, uint8_t, uintptr_t)>(ue::kBeginSpawn)(ctx, cls, &t, 1, 0);
		if (a)
			gb::fn<uintptr_t(__fastcall *)(uintptr_t, const Xform *)>(ue::kFinishSpawn)(a, &t);
		return a;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

void swap_effects(int side, int ch)
{
	const ULONGLONG t0 = GetTickCount64();
	uintptr_t pawn = 0, holder = 0;
	ue::each([&](uintptr_t o) {
		if (pawn)
			return;
		const std::string c = ue::cname(o);
		int pn = -1;
		if (c.rfind("BP_Character_", 0) == 0 && ue::oname(o).rfind("Default__", 0) != 0 && t7::rd(o + 0x3E0, pn) && pn == side)
			pawn = o;
	});
	if (!pawn)
		return logf("moku fx: no fighter pawn with PlayerNumber %d", side);
	if (pawn != g_fx_world[side])
		g_fx_world[side] = pawn, g_fx_spawned[side].clear(), g_fx_own[side] = ue::q(pawn + 0x3F0);
	const uintptr_t cur = uintptr_t(ue::q(pawn + 0x3F0));
	int slot = -1;
	ue::each([&](uintptr_t o) {
		if (holder)
			return;
		int n = 0;
		const uint64_t a = ue::q(o + 0x528);
		if (t7::rd(o + 0x530, n) && n == 2 && a && (ue::q(a) == cur || ue::q(a + 8) == cur))
			holder = o, slot = ue::q(a) == cur ? 0 : 1;
	});
	uintptr_t want = 0;
	const std::string code = moku::code(ch);
	if (auto it = g_fx_spawned[side].find(ch); it != g_fx_spawned[side].end())
		want = it->second;
	else
	{
		const char *asset = fx_asset(code);
		if (!asset)
			return logf("moku fx: no effect manager known for %s", code.c_str());
		wchar_t path[200];
		swprintf(path, 200, L"/Game/Effect/TK75/Character/%hs/%hs.%hs_C", code.c_str(), asset, asset);
		const uintptr_t cls_cls = uintptr_t(ue::q(uintptr_t(ue::q(cur + 0x10)) + 0x10)); // the manager's class's class (BlueprintGeneratedClass)
		const uintptr_t cls = cur && cls_cls ? load_guarded(cls_cls, path) : 0;
		const ULONGLONG t1 = GetTickCount64();
		want = cls ? spawn_guarded(pawn, cls) : 0;
		MK_DLOG("moku fx: %ls -> class %p (%s, loaded in %llu ms) -> spawned %p (%s) in %llu ms", path, (void *)cls, ue::oname(cls).c_str(),
			t1 - t0, (void *)want, want ? ue::oname(want).c_str() : "-", GetTickCount64() - t1);
		if (!want)
			return logf("moku fx: %ls could not be loaded / spawned", path);
		construct_maps(want);
		g_fx_spawned[side][ch] = want;
		// what differs between the fighter's own manager and ours (a player number / owner field would show here)
		std::string diff;
		for (uintptr_t off = 0x28; off < 0x440 && diff.size() < 900; off += 4)
		{
			uint32_t a = 0, b = 0;
			t7::rd(cur + off, a), t7::rd(want + off, b);
			if (a != b && (a < 0x10000 || b < 0x10000))
				diff += " +" + std::to_string(off) + ":" + std::to_string(a) + "/" + std::to_string(b);
		}
		MK_DLOG("moku fx: small fields that differ (own/ours, decimal offsets):%s", diff.c_str());
	}
	*reinterpret_cast<volatile uint64_t *>(pawn + 0x3F0) = want;
	if (holder && slot >= 0)
		*reinterpret_cast<volatile uint64_t *>(ue::q(holder + 0x528) + 8 * slot) = want;
	MK_DLOG("moku fx: P%d's pawn %s %p: effect manager %p (%s) -> %p (%s); list holder %p (%s) slot %d; %llu ms", side + 1, ue::cname(pawn).c_str(),
		(void *)pawn, (void *)cur, ue::oname(cur).c_str(), (void *)want, ue::oname(want).c_str(), (void *)holder, ue::cname(holder).c_str(), slot,
		GetTickCount64() - t0);
}

// ---------------------------------------------------------------- live probe 3 (2026-12-20): the copied character's MISSILES
// the research notes "Character effects and projectiles": the game raises missile events through virtual functions of its interface object
// (vtable 0x27AE530): +0xC8 request 0x2D86C0 (this, handle, player, effect id, game pos*, game dir*), +0xD0 update 0x2D8760 (this,
// handle, player, pos*, dir*), +0xD8 end 0x2D85B0 (this, handle, player, kind: 1 hit, 3 hit wall, 4 hit floor, 2 guard, 5 expired,
// 6 clash, 7 cancel) -> the pawn's blueprint, whose missile manager component spawns the class its MissileInfo table names for the
// effect id. 0x2E53A0 converts a game vector to Unreal's. A pawn without that blueprint shows nothing, so for the copied side we
// spawn / move / end the missile ourselves (tables read from the four pawn blueprints).
namespace mis {
constexpr uintptr_t kRequest = 0x2D86C0, kUpdate = 0x2D8760, kEnd = 0x2D85B0, kToUe = 0x2E53A0;
struct Table { int ch; const char *cls[8]; };
const Table kTables[] = {
	{ 32, { "BP_ParticleMissileHadou", "BP_ParticleMissileFireHadou", "BP_ParticleMissileExHadou", "BP_ParticleMissileSKHHadou",
		"BP_ParticleMissileFireHadouL", "BP_ParticleMissileZKHadou", "BP_ParticleMissileFireHadouL_storymode", nullptr } }, // Akuma
	{ 36, { "BP_ParticleMissileELZ", "BP_ParticleMissileELZsuper", "BP_ParticleMissile_L_ELZ", "BP_ParticleMissile_EX_ELZ" } }, // Eliza
	{ 44, { nullptr, "BP_ParticleMissile_MRZ_01", "BP_ParticleMissile_MRZ_02" } },                                               // Noctis
	{ 43, { nullptr, "BP_ParticleMissile_MRY", "BP_ParticleMissile_MRY_Dubble", "BP_ParticleMissile_MRY_Airbullet",              // Geese
		"BP_ParticleMissile_MRY_EX01", "BP_ParticleMissile_MRY_EX02", "BP_ParticleMissile_MRY_SuperBullet", "BP_ParticleMissile_MRY_Dubble_start" } },
};
struct Live { uintptr_t actor = 0; int idx = -1; ULONGLONG end_at = 0; };
std::map<int, Live> g_live; // handle -> our missile
std::map<std::string, uintptr_t> g_cls; // class cache (per fight: cleared with the world)
uintptr_t g_cls_world = 0;
int g_prop_at = -1; // UProperty's offset field (+0x44 or +0x50), found from K2_SetActorLocationAndRotation's parameters

bool alive(const Live &l)
{
	const uint64_t items = ue::q(t7::exe_base() + ue::kObjects + 0x10);
	uint64_t o = 0;
	int flags = 0;
	return l.actor && l.idx >= 0 && t7::rd(items + uint64_t(l.idx) * 24, o) && o == l.actor && t7::rd(items + uint64_t(l.idx) * 24 + 8, flags) &&
		!(flags & (1 << 29));
}
uintptr_t find_fn(uintptr_t obj, const char *name)
{
	for (uintptr_t c = uintptr_t(ue::q(obj + 0x10)); c; c = uintptr_t(ue::q(c + 0x30)))
		for (uintptr_t f = uintptr_t(ue::q(c + 0x38)); f; f = uintptr_t(ue::q(f + 0x28)))
			if (ue::oname(f) == name && ue::cname(f) == "Function")
				return f;
	return 0;
}
int prop_off(uintptr_t fn, const char *name)
{
	for (uintptr_t f = uintptr_t(ue::q(fn + 0x38)); f; f = uintptr_t(ue::q(f + 0x28)))
		if (ue::oname(f) == name)
		{
			int v = -1;
			t7::rd(f + uintptr_t(g_prop_at), v);
			return v;
		}
	return -1;
}
bool call_guarded(uintptr_t obj, uintptr_t fn, void *parms)
{
	__try
	{
		const uint64_t vt = *reinterpret_cast<uint64_t *>(obj);
		reinterpret_cast<void(__fastcall *)(uintptr_t, uintptr_t, void *)>(*reinterpret_cast<uint64_t *>(vt + 0x1B8))(obj, fn, parms);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void move(uintptr_t a, const float pos[3], const float dir[3])
{
	const uintptr_t fn = find_fn(a, "K2_SetActorLocationAndRotation");
	if (!fn)
		return;
	if (g_prop_at < 0) // which field holds a property's offset: NewLocation = 0, NewRotation = 12
		for (int at : { 0x44, 0x4C, 0x50 })
		{
			g_prop_at = at;
			if (prop_off(fn, "NewLocation") == 0 && prop_off(fn, "NewRotation") == 12)
				break;
			g_prop_at = -2;
		}
	if (g_prop_at < 0)
		return void(logf("moku missiles: the property offset field was not found - missiles stay where they spawned"));
	alignas(16) uint8_t p[0x400] = {};
	memcpy(p + prop_off(fn, "NewLocation"), pos, 12);
	const float rot[3] = { float(atan2(dir[2], sqrt(dir[0] * dir[0] + dir[1] * dir[1])) * 57.29578), float(atan2(dir[1], dir[0]) * 57.29578), 0.f };
	memcpy(p + prop_off(fn, "NewRotation"), rot, 12);
	if (const int t = prop_off(fn, "bTeleport"); t >= 0)
		p[t] = 1;
	call_guarded(a, fn, p);
}
void event(uintptr_t a, const char *name, int wall = 0, int floor = 0)
{
	const uintptr_t fn = find_fn(a, name);
	if (!fn)
		return void(logf("moku missiles: %s has no %s", ue::cname(a).c_str(), name));
	alignas(16) uint8_t p[0x100] = {};
	if (g_prop_at >= 0)
	{
		if (const int w = prop_off(fn, "bHitWall"); w >= 0)
			p[w] = uint8_t(wall);
		if (const int f = prop_off(fn, "bHitFloor"); f >= 0)
			p[f] = uint8_t(floor);
	}
	call_guarded(a, fn, p);
}
const char *class_for(int ch, int effect)
{
	for (const Table &t : kTables)
		if (t.ch == ch && effect >= 0 && effect < 8)
			return t.cls[effect];
	return nullptr;
}
bool ours(int player) { return player >= 0 && player <= 1 && g_act[player].load() && g_cur[player] && !secret::g_boss_fight; }

using Req = void(__fastcall *)(uintptr_t, int, int, int, const float *, const float *);
using Upd = void(__fastcall *)(uintptr_t, int, int, const float *, const float *);
using End = void(__fastcall *)(uintptr_t, int, int, int);
Req g_req = nullptr;
Upd g_upd = nullptr;
End g_end = nullptr;
void to_ue(const float *g, float out[3]) { gb::fn<void(__fastcall *)(float *, const float *)>(kToUe)(out, g); }

void __fastcall on_request(uintptr_t self, int handle, int player, int effect, const float *gpos, const float *gdir)
{
	g_req(self, handle, player, effect, gpos, gdir);
	if (!ours(player))
		return void(any_act() ? MK_DLOG("moku missiles: request handle %d, P%d, effect id %d (not ours)", handle, player + 1, effect) : void());
	float pos[3], dir[3];
	to_ue(gpos, pos), to_ue(gdir, dir);
	const char *c = class_for(g_cur[player]->ch, effect);
	const uintptr_t world = g_fx_world[player];
	MK_DLOG("moku missiles: request handle %d, P%d, effect id %d -> %s at %.0f %.0f %.0f", handle, player + 1, effect, c ? c : "(no class)", pos[0], pos[1], pos[2]);
	if (!c || !world)
		return;
	if (g_cls_world != g_fx_world[0] && g_cls_world != g_fx_world[1]) // a new fight (either side's pawn)
		g_cls.clear(), g_live.clear(), g_cls_world = world;
	uintptr_t cls = g_cls[c];
	if (!cls)
	{
		wchar_t path[200];
		swprintf(path, 200, L"/Game/Character/Missiles/%hs.%hs_C", c, c);
		const uintptr_t cls_cls = uintptr_t(ue::q(uintptr_t(ue::q(world + 0x10)) + 0x10)); // BlueprintGeneratedClass
		g_cls[c] = cls = load_guarded(cls_cls, path);
		MK_DLOG("moku missiles: class %ls -> %p", path, (void *)cls);
		if (!cls)
			return;
	}
	Xform t;
	memcpy(t.pos, pos, 12);
	const double yaw = atan2(dir[1], dir[0]) / 2, pitch = atan2(dir[2], sqrt(dir[0] * dir[0] + dir[1] * dir[1])) / 2;
	t.rot[0] = float(sin(pitch) * sin(yaw)), t.rot[1] = float(-sin(pitch) * cos(yaw)), t.rot[2] = float(cos(pitch) * sin(yaw)), t.rot[3] = float(cos(pitch) * cos(yaw));
	const uintptr_t a = spawn_xf(world, cls, t);
	int idx = -1;
	t7::rd(a + 0xC, idx);
	g_live[handle] = Live{ a, idx, 0 };
	MK_DLOG("moku missiles: spawned %p (%s, object %d)", (void *)a, a ? ue::oname(a).c_str() : "-", idx);
}
void __fastcall on_update(uintptr_t self, int handle, int player, const float *gpos, const float *gdir)
{
	g_upd(self, handle, player, gpos, gdir);
	if (!ours(player))
		return;
	auto it = g_live.find(handle);
	if (it == g_live.end() || !alive(it->second) || it->second.end_at)
		return;
	float pos[3], dir[3];
	to_ue(gpos, pos), to_ue(gdir, dir);
	move(it->second.actor, pos, dir);
}
constexpr uintptr_t kTerminate = 0x295D10; // ATekkenCharacterMissile: its particle component off (+0x388, vtable +0x1F8), then the actor ends
void terminate(uintptr_t a)
{
	__try { gb::fn<void(__fastcall *)(uintptr_t)>(kTerminate)(a); }
	__except (EXCEPTION_EXECUTE_HANDLER) {}
}
void __fastcall on_end(uintptr_t self, int handle, int player, int kind)
{
	g_end(self, handle, player, kind);
	if (any_act())
		MK_DLOG("moku missiles: end handle %d, P%d, kind %d%s", handle, player + 1, kind, ours(player) ? "" : " (not ours)");
	if (!ours(player))
		return;
	auto it = g_live.find(handle);
	if (it == g_live.end() || !alive(it->second))
		return;
	const uintptr_t a = it->second.actor;
	switch (kind)
	{
	case 1: case 3: case 4: event(a, "HitMissile", kind == 3, kind == 4); break;
	case 2: event(a, "GuardedMissile"); break;
	case 5: event(a, "ExpiredMissile"); break;
	case 6: event(a, "ClashedMissile"); break;
	default: // the cancel follows every end: the game's component then terminates the missile (0x29CA20 -> TerminateMissile 0x295D10)
		event(a, "CanceledMissile");
		terminate(a);
		g_live.erase(it);
		return;
	}
	it->second.end_at = GetTickCount64();
}
// game thread (tick): a missile still there 4 s after its end goes
void tick()
{
	for (auto it = g_live.begin(); it != g_live.end();)
	{
		if (!alive(it->second))
			it = g_live.erase(it);
		else if (it->second.end_at && GetTickCount64() - it->second.end_at > 4000)
		{
			MK_DLOG("moku missiles: %s still there 4 s after its end - destroyed", ue::oname(it->second.actor).c_str());
			terminate(it->second.actor);
			it = g_live.erase(it);
		}
		else
			++it;
	}
}
void install()
{
	const uintptr_t b = t7::exe_base();
	if (MH_CreateHook(reinterpret_cast<void *>(b + kRequest), reinterpret_cast<void *>(&on_request), reinterpret_cast<void **>(&g_req)) != MH_OK ||
		MH_CreateHook(reinterpret_cast<void *>(b + kUpdate), reinterpret_cast<void *>(&on_update), reinterpret_cast<void **>(&g_upd)) != MH_OK ||
		MH_CreateHook(reinterpret_cast<void *>(b + kEnd), reinterpret_cast<void *>(&on_end), reinterpret_cast<void **>(&g_end)) != MH_OK ||
		MH_EnableHook(reinterpret_cast<void *>(b + kRequest)) != MH_OK || MH_EnableHook(reinterpret_cast<void *>(b + kUpdate)) != MH_OK ||
		MH_EnableHook(reinterpret_cast<void *>(b + kEnd)) != MH_OK)
		logf("moku missiles: hooks could not be installed");
	else
		logf("moku missiles: hooks on (request / update / end)");
}
} // namespace mis


// ---------------------------------------------------------------- live probe 4 (2026-12-21): which game events reach the fighters
// Noctis's daggers / sword, Kunimitsu's kunai, Devil Jin's laser and Leroy's dog raise no missile event. The game tells a character's
// blueprint things through named events (FName globals 0x34D7000..0x34D7758: OnItemThrow*, OnItemSpawnAndAttach, setMrzWeaponVisibility,
// OnMrzChange*, OnNsbDogAnimationStart, SetAllyLocationAndRotation, OnCheckAbilityItemEquipped ...), all through UObject::ProcessEvent.
// With the F1 switch on, every such event is logged once per change (object, its player, the first parameter bytes), for both fighters:
// a real character's events next to the copied ones show what the copy is missing.
namespace evlog {
std::atomic<bool> g_on{ false }; // dev event log: was on for the Mokujin probes, off again with M1 (2026-12-21); on for the sword test, off again (2026-12-22)
std::atomic<bool> g_need{ false }; // probe 8 needs the hook (weapon events), logging or not
void (*g_cb)(uintptr_t obj, uintptr_t fn, void *parms) = nullptr;
using PE = void(__fastcall *)(uintptr_t, uintptr_t, void *);
PE g_orig = nullptr;
std::vector<uint8_t> g_want; // FName index -> 1 = log
bool g_tried = false;
uintptr_t g_last_obj = 0, g_last_fn = 0;
int g_rep = 0;
// probe 9 (Devil Jin's laser): BP_dvjEffectManager Effects = 0 nomal, 100 beam, 2 beamcharge, 1 chargeball, 4 chargehit; the copy
// gets SpawnBone(100 / 2, bone 5) like the real Devil Jin but no beam shows - log where the spawned component sits
int g_spawn_idx = -1;
struct Watch { uintptr_t psc = 0; ULONGLONG at = 0; int id = 0, n = 0; };
std::vector<Watch> g_watch;
int cls_prop(uintptr_t o, const char *n)
{
	for (uintptr_t c = uintptr_t(ue::q(o + 0x10)); c; c = uintptr_t(ue::q(c + 0x30)))
		for (uintptr_t f = uintptr_t(ue::q(c + 0x38)); f; f = uintptr_t(ue::q(f + 0x28)))
			if (ue::oname(f) == n)
			{
				int v = -1;
				t7::rd(f + 0x50, v);
				return v;
			}
	return -1;
}
int fn_prop(uintptr_t fn, const char *name)
{
	for (uintptr_t f = uintptr_t(ue::q(fn + 0x38)); f; f = uintptr_t(ue::q(f + 0x28)))
		if (ue::oname(f) == name)
		{
			int v = -1;
			t7::rd(f + 0x50, v);
			return v;
		}
	return -1;
}
bool vec_call(uintptr_t o, const char *fname, float out[3], const char *arg_name = nullptr, int arg = 0)
{
	const uintptr_t f = mis::find_fn(o, fname);
	if (!f)
		return false;
	alignas(16) uint8_t p[0x40] = {};
	if (arg_name)
		if (const int a = fn_prop(f, arg_name); a >= 0 && a < 0x30)
			memcpy(p + a, &arg, 4);
	const int r = fn_prop(f, "ReturnValue");
	if (r < 0 || r > 0x34 || !mis::call_guarded(o, f, p))
		return false;
	memcpy(out, p + r, 12);
	return true;
}
void describe(uintptr_t psc, const char *when, int id)
{
	if (!ue::alive(psc))
		return logf("moku laser: effect %d component %p %s - gone", id, (void *)psc, when);
	const int ap = cls_prop(psc, "AttachParent"), as = cls_prop(psc, "AttachSocketName"), tp = cls_prop(psc, "Template");
	const uintptr_t par = ap > 0 ? uintptr_t(ue::q(psc + uintptr_t(ap))) : 0;
	int sock = 0;
	if (as > 0)
		t7::rd(psc + uintptr_t(as), sock);
	float at[3] = {}, pat[3] = {}, sat[3] = {};
	const bool a = vec_call(psc, "K2_GetComponentLocation", at), b = par && vec_call(par, "K2_GetComponentLocation", pat);
	const bool c = par && sock > 0 && vec_call(par, "GetSocketLocation", sat, "InSocketName", sock);
	logf("moku laser: effect %d %s: %s %p template %s | at %s(%.0f %.0f %.0f) | parent %s (%s, owner %s) at %s(%.0f %.0f %.0f) | socket '%s' at %s(%.0f %.0f %.0f)",
		id, when, ue::cname(psc).c_str(), (void *)psc, tp > 0 ? ue::oname(uintptr_t(ue::q(psc + uintptr_t(tp)))).c_str() : "?", a ? "" : "?", at[0], at[1], at[2],
		par ? ue::oname(par).c_str() : "-", par ? ue::cname(par).c_str() : "-", par ? ue::oname(uintptr_t(ue::q(par + 0x20))).c_str() : "-", b ? "" : "?",
		pat[0], pat[1], pat[2], sock > 0 ? ue::name(sock).c_str() : "-", c ? "" : "?", sat[0], sat[1], sat[2]);
}
int player_of(uintptr_t o)
{
	for (int up = 0; o && up < 4; ++up, o = uintptr_t(ue::q(o + 0x20)))
		if (ue::cname(o).rfind("BP_Character_", 0) == 0)
		{
			int p = -1;
			t7::rd(o + 0x3E0, p);
			return p;
		}
	return -1;
}
void __fastcall hook(uintptr_t obj, uintptr_t fn, void *parms)
{
	if (g_cb && fn)
		g_cb(obj, fn, parms);
	// probe 9: a character effect manager's SpawnBone of Devil Jin's beam (100) / beam charge (2): the emitters it adds
	int pid = -1, em = -1, before = 0;
	if (g_on.load(std::memory_order_relaxed) && fn && parms && g_spawn_idx > 0 && *reinterpret_cast<const int *>(fn + 0x18) == g_spawn_idx)
	{
		pid = *static_cast<const int *>(parms);
		if ((pid == 100 || pid == 2) && ue::cname(obj).find("dvjEffectManager") != std::string::npos && (em = cls_prop(obj, "Emitters")) > 0)
			t7::rd(obj + uintptr_t(em) + 8, before);
		else
			pid = -1;
	}
	if (g_on.load(std::memory_order_relaxed) && fn)
	{
		const int i = *reinterpret_cast<const int *>(fn + 0x18);
		if (i > 0 && size_t(i) < g_want.size() && g_want[size_t(i)])
		{
			if (obj == g_last_obj && fn == g_last_fn)
				++g_rep;
			else
			{
				if (g_rep)
					logf("moku events:   (x%d more)", g_rep);
				g_rep = 0, g_last_obj = obj, g_last_fn = fn;
				uint8_t b[24] = {};
				if (parms)
					t7::safe_copy(b, uintptr_t(parms), sizeof b);
				const int p = player_of(obj);
				logf("moku events: P%d %s (%s) <- %s  [%02X %02X %02X %02X  %02X %02X %02X %02X  %02X %02X %02X %02X  %02X %02X %02X %02X]",
					p + 1, ue::oname(obj).c_str(), ue::cname(obj).c_str(), ue::name(i).c_str(), b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7],
					b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
			}
		}
	}
	g_orig(obj, fn, parms);
	if (pid >= 0 && em > 0)
	{
		int after = 0;
		t7::rd(obj + uintptr_t(em) + 8, after);
		const uint64_t arr = ue::q(obj + uintptr_t(em));
		logf("moku laser: SpawnBone(%d, bone %d) on %s - emitters %d -> %d", pid, static_cast<const int *>(parms)[3], ue::oname(obj).c_str(), before, after);
		for (int k = (std::max)(0, before); arr && k < after && k < before + 8; ++k)
			if (const uintptr_t c = uintptr_t(ue::q(uintptr_t(arr) + uintptr_t(k) * 8)))
				describe(c, "spawned", pid), g_watch.push_back({ c, GetTickCount64() + 150, pid, 0 });
	}
}
// game thread: the hook goes on the first time the switch is on (the names exist by then)
void tick()
{
	for (size_t k = 0; k < g_watch.size();) // probe 9: the beam again 0.15 / 0.3 / 0.45 s after its spawn
		if (GetTickCount64() >= g_watch[k].at)
		{
			char w[32];
			snprintf(w, sizeof w, "%d ms later", (g_watch[k].n + 1) * 150);
			describe(g_watch[k].psc, w, g_watch[k].id);
			if (++g_watch[k].n >= 3)
				g_watch.erase(g_watch.begin() + ptrdiff_t(k));
			else
				g_watch[k].at += 150, ++k;
		}
		else
			++k;
	if (!(g_on.load() || g_need.load()) || g_tried)
		return;
	g_tried = true;
	const uintptr_t b = t7::exe_base();
	for (uintptr_t g = 0x34D7000; g <= 0x34D7758; g += 8)
	{
		int i = 0;
		t7::rd(b + g, i);
		const std::string n = ue::name(i);
		if (i <= 0 || n.empty() || n.rfind("Get", 0) == 0 || n.rfind("Is", 0) == 0 || n.rfind("Input", 0) == 0 || n.rfind("OnInput", 0) == 0 ||
			n == "TickState" || n == "OnFootStep" || n == "OnFootStepSound" || n == "RequestFootstep" || n == "RequestSoundFootstep")
			continue;
		if (n == "SpawnBone")
			g_spawn_idx = i;
		if (size_t(i) >= g_want.size())
			g_want.resize(size_t(i) + 1);
		g_want[size_t(i)] = 1;
	}
	// UObject::ProcessEvent = vtable +0x1B8 of any UFunction (not overridden there)
	uintptr_t f = 0;
	ue::each([&](uintptr_t o) { if (!f && ue::cname(o) == "Function") f = o; });
	const uintptr_t pe = f ? uintptr_t(ue::q(ue::q(f) + 0x1B8)) : 0;
	if (pe && MH_CreateHook(reinterpret_cast<void *>(pe), reinterpret_cast<void *>(&hook), reinterpret_cast<void **>(&g_orig)) == MH_OK &&
		MH_EnableHook(reinterpret_cast<void *>(pe)) == MH_OK)
		logf("moku events: logging on (ProcessEvent exe+0x%llX, %zu names)", (unsigned long long)(pe - b), size_t(std::count(g_want.begin(), g_want.end(), 1)));
	else
		logf("moku events: the hook could not be installed");
}
} // namespace evlog


// ---------------------------------------------------------------- live probe 8 (2026-12-21): the copied character's WEAPON PICTURES
// The weapons are costume items of the EXTRA slot (CustomizeCharacterItem CCI_<code>_exp_*), skinned meshes on the weapon (ATH_*)
// bones; each item piece is a SkeletalMeshComponent with its own AB_CH_base_Skeleton anim instance, which takes the bones from the
// fighter's game bone buffer BY NAME - so with probe 7's appended weapon bones they follow the copied moves. The pawn's item manager
// (ItemManagerComponent_C, outer = the pawn; EquipInfo list +0xE8 / count +0xF0, 0x38 a record: CCI +0x00, slot +0x09, parent
// +0x0A, the piece +0x10) equips one with its blueprint function EquipExtraItem(CCI) - Jin's own hair pieces came that way.
// Noctis: six hidden pieces (EMrzWeaponItemType 0 bastardsword, 1 king, 2 midsword, 3 shield, 4 shortsword, 5 spear) that his pawn
// shows / hides on the game's setMrzWeaponVisibility(item, on) event - every pawn gets that event, ours answers it here.
// Kunimitsu: CCI_knm_exp_1p (her blades, also her mask) stays shown. Pieces are only hidden when not wanted, never removed.
namespace wpn {
std::atomic<bool> g_on{ true }; // Mokujin's weapon pieces (dev F1 switch, on = the feature)
struct Piece { uintptr_t cci = 0, comp = 0; bool want = false, vis = true; }; // vis: what we last set (a new piece shows)
uintptr_t g_cci_cls = 0;
// M1b: one state per side (two Mokujins); the functions below work on g_x, which every entry point sets to its side's
struct W
{
	uintptr_t pawn = 0, mgr = 0, vis_fn = 0;
	ULONGLONG back_at = 0;                        // 8e: when to send Kunimitsu's "back item visible" (0 = sent / none)
	std::map<std::string, std::vector<Piece>> sets; // code -> its pieces on pawn
	std::string cur;                              // the code whose pieces are in use now
};
W g_w[2];
W *g_x = &g_w[0];
const char *const kMrz[] = { "_bastardsword", "_king", "_midsword", "_shield", "_shortsword", "_spear" };
uintptr_t pawn_of(int side)
{
	uintptr_t pawn = 0;
	ue::each([&](uintptr_t o) {
		int pn = -1;
		if (!pawn && ue::cname(o).rfind("BP_Character_", 0) == 0 && ue::oname(o).rfind("Default__", 0) != 0 && t7::rd(o + 0x3E0, pn) && pn == side)
			pawn = o;
	});
	return pawn;
}
uintptr_t mgr_of(uintptr_t pawn)
{
	uintptr_t m = 0;
	ue::each([&](uintptr_t o) {
		if (!m && uintptr_t(ue::q(o + 0x20)) == pawn && ue::cname(o).rfind("ItemManagerComponent", 0) == 0)
			m = o;
	});
	return m;
}
int poff(uintptr_t fn, const char *name)
{
	for (uintptr_t f = uintptr_t(ue::q(fn + 0x38)); f; f = uintptr_t(ue::q(f + 0x28)))
		if (ue::oname(f) == name)
		{
			int v = -1;
			t7::rd(f + 0x50, v); // UProperty offset (UE 4.14 build: +0x50, read live 2026-12-21)
			return v;
		}
	return -1;
}
void set_vis(uintptr_t comp, bool on)
{
	const uintptr_t fn = comp ? mis::find_fn(comp, "SetVisibility") : 0;
	if (!fn)
		return;
	alignas(16) uint8_t p[0x40] = {};
	const int a = poff(fn, "bNewVisibility"), b = poff(fn, "bPropagateToChildren");
	if (a >= 0 && a < 0x40)
		p[a] = on;
	if (b >= 0 && b < 0x40)
		p[b] = 1;
	mis::call_guarded(comp, fn, p);
	// 8b: a hidden piece also stops ticking (its anim instance reads the weapon bones by slot; none when they are gone)
	if (const uintptr_t tf = mis::find_fn(comp, "SetComponentTickEnabled"))
	{
		alignas(16) uint8_t q[0x40] = {};
		if (const int e = poff(tf, "bEnabled"); e >= 0 && e < 0x40)
			q[e] = on;
		mis::call_guarded(comp, tf, q);
	}
}
// the piece the item manager made for a CCI (0 = not (yet))
uintptr_t comp_for(uintptr_t cci)
{
	const uint64_t a = ue::q(g_x->mgr + 0xE8);
	int n = 0;
	t7::rd(g_x->mgr + 0xF0, n);
	for (int i = 0; a && i < n && i < 64; ++i)
		if (ue::q(uintptr_t(a) + uintptr_t(i) * 0x38) == cci)
			return uintptr_t(ue::q(uintptr_t(a) + uintptr_t(i) * 0x38 + 0x10));
	return 0;
}
void put8(uintptr_t a, uint8_t v)
{
	__try { *reinterpret_cast<volatile uint8_t *>(a) = v; }
	__except (EXCEPTION_EXECUTE_HANDLER) {}
}
uintptr_t equip(const std::string &code, const char *suffix)
{
	if (!g_cci_cls) // CustomizeCharacterItem's class, from the fighter's own first item
		if (const uint64_t a = ue::q(g_x->mgr + 0xE8))
			g_cci_cls = uintptr_t(ue::q(uintptr_t(ue::q(a)) + 0x10));
	std::string up = code;
	for (char &c : up)
		c = char(toupper(uint8_t(c)));
	wchar_t path[260];
	swprintf(path, 260, L"/Game/Character/Item/Customize/%hs/EXTRA/CCI_%hs_exp_1p%hs.CCI_%hs_exp_1p%hs", up.c_str(), code.c_str(), suffix, code.c_str(), suffix);
	const uintptr_t cci = g_cci_cls ? load_guarded(g_cci_cls, path) : 0;
	const uintptr_t fn = cci ? mis::find_fn(g_x->mgr, "EquipExtraItem") : 0;
	const int at = fn ? poff(fn, "CCI") : -1;
	bool ok = false;
	if (fn && at >= 0 && at < 0x3F8)
	{
		// 8b: EquipExtraItem removes the EXTRA pieces already there (Jin went bald, each Noctis piece replaced the one before): every
		// EXTRA record (slot 13) goes to UNASSIGNED (14) for the call, then back (ours too)
		std::vector<uintptr_t> own;
		const auto recs = [&](auto f) {
			const uint64_t a = ue::q(g_x->mgr + 0xE8);
			int n = 0;
			t7::rd(g_x->mgr + 0xF0, n);
			for (int i = 0; a && i < n && i < 64; ++i)
				f(uintptr_t(a) + uintptr_t(i) * 0x38);
		};
		recs([&](uintptr_t r) { uint8_t pos = 0; if (t7::rd(r + 9, pos) && pos == 13) own.push_back(uintptr_t(ue::q(r))), put8(r + 9, 14); });
		alignas(16) uint8_t p[0x400] = {};
		memcpy(p + at, &cci, 8);
		ok = mis::call_guarded(g_x->mgr, fn, p);
		recs([&](uintptr_t r) {
			const uintptr_t c = uintptr_t(ue::q(r));
			if (std::find(own.begin(), own.end(), c) != own.end() || c == cci)
				put8(r + 9, 13); // 8d: ours stay EXTRA too (8b/c kept them at 14: no kunai throw, all blades shown)
		});
	}
	const uintptr_t comp = cci ? comp_for(cci) : 0;
	MK_DLOG("moku weapons: %ls -> %p (%s), EquipExtraItem %s, piece %p (%s %s)", path, (void *)cci, cci ? ue::oname(cci).c_str() : "-",
		!fn ? "missing" : ok ? "called" : "FAILED", (void *)comp, comp ? ue::cname(comp).c_str() : "-", comp ? ue::oname(uintptr_t(ue::q(comp + 0x6C8))).c_str() : "");
	return cci;
}
void apply(Piece &pc)
{
	if (!pc.comp)
		pc.comp = comp_for(pc.cci);
	if (pc.comp && ue::alive(pc.comp))
		set_vis(pc.comp, pc.want), pc.vis = pc.want;
}
void forget_x();
// 8h: only pieces still shown, and only while their pawn lives - 8g called every piece every frame once the copy was off, and after
// the simple select menu rebuilt the fight (old pawn and pieces freed) each call faulted: the loading screen hung
void hide_x()
{
	if (g_x->pawn && !ue::alive(g_x->pawn))
		return forget_x();
	for (auto &[c, v] : g_x->sets)
		for (Piece &pc : v)
			if (pc.vis)
				pc.want = false, apply(pc);
	g_x->cur.clear();
}
void hide_all(int s) { g_x = &g_w[s & 1]; hide_x(); }
// ProcessEvent hook (evlog): Noctis's weapon event on our pawn
void on_event_x(uintptr_t obj, uintptr_t fn, void *parms);
void on_event(uintptr_t obj, uintptr_t fn, void *parms)
{
	for (W &w : g_w)
		if (obj && obj == w.pawn)
			g_x = &w, on_event_x(obj, fn, parms);
}
void on_event_x(uintptr_t obj, uintptr_t fn, void *parms)
{
	if (obj != g_x->pawn || fn != g_x->vis_fn || !parms || g_x->cur != "mrz" || !g_on.load(std::memory_order_relaxed))
		return;
	const uint8_t item = static_cast<const uint8_t *>(parms)[0], on = static_cast<const uint8_t *>(parms)[1];
	auto it = g_x->sets.find("mrz");
	if (it == g_x->sets.end() || item >= it->second.size())
		return;
	Piece &pc = it->second[item];
	pc.want = on != 0;
	apply(pc);
	MK_DLOG("moku weapons: Noctis's weapon %d %s (piece %p)", item, on ? "shown" : "hidden", (void *)pc.comp);
}
void forget_x() { *g_x = W{}; }
void forget(int s) { g_x = &g_w[s & 1]; forget_x(); }
// Practice fix (2026-12-22): 1 = this side uses code's pieces and every one of them exists, 0 = not yet, -1 = code has no pieces
int pieces_ready(int s, const std::string &code)
{
	const bool has = code == "mrz" || code == "knm" || code == "yos" || code == "nsa" || code == "frv" || code == "nsb";
	if (!has)
		return -1;
	const W &w = g_w[s & 1];
	if (w.cur != code)
		return 0;
	const auto it = w.sets.find(code);
	if (it == w.sets.end() || it->second.empty())
		return 0;
	for (const Piece &pc : it->second)
		if (!pc.comp)
			return 0;
	return 1;
}
// 8e: switching Noctis -> Kunimitsu, her hand dagger and back sheath only came with "reset position", which sends
// BP_EventDispatcher_C::OnMrXBackItemVisible(IsVisible = true) (also at every round start). The copy sends the same once.
void send_back_visible()
{
	uintptr_t d = 0;
	ue::each([&](uintptr_t o) {
		if (!d && ue::cname(o) == "BP_EventDispatcher_C" && ue::oname(o).rfind("Default__", 0) != 0)
			d = o;
	});
	const uintptr_t fn = d ? mis::find_fn(d, "OnMrXBackItemVisible") : 0;
	const int at = fn ? poff(fn, "IsVisible") : -1;
	bool ok = false;
	if (at >= 0 && at < 0x40)
	{
		alignas(16) uint8_t p[0x40] = {};
		p[at] = 1;
		ok = mis::call_guarded(d, fn, p);
	}
	MK_DLOG("moku weapons: Kunimitsu's back item event (dispatcher %p): %s", (void *)d, !fn ? "missing" : ok ? "sent" : "FAILED");
}
// game thread, in a fight; ch = the copied character (-1 = none)
void tick(int side, int ch, int skel_mode, bool skel_ready)
{
	g_x = &g_w[side & 1];
	evlog::g_cb = &on_event;
	evlog::g_need = g_on.load();
	const std::string code = g_on.load() && ch >= 0 && skel_mode > 0 ? moku::code(ch) : std::string();
	// 8f: one always-shown EXTRA piece each: Kunimitsu (blades), Yoshimitsu (sword), Negan (nsa, Lucille), Master Raven (frv, sword)
	const bool single = code == "knm" || code == "yos" || code == "nsa" || code == "frv" || code == "nsb"; // 10: Leroy's cane
	const bool has = code == "mrz" || single;
	if (!has)
	{
		if (!g_x->cur.empty())
			hide_x();
		return;
	}
	if (!skel_ready)
		return; // 8d: the pieces take their bones when made - only once the skeleton has them
	if (g_x->pawn && !ue::alive(g_x->pawn))
		forget_x();
	const uintptr_t pawn = pawn_of(side);
	if (!pawn)
		return;
	if (pawn != g_x->pawn)
		forget_x(), g_x->pawn = pawn, g_x->mgr = mgr_of(pawn), g_x->vis_fn = mis::find_fn(pawn, "setMrzWeaponVisibility"),
			MK_DLOG("moku weapons: P%d's pawn %p, item manager %p (%s)", side + 1, (void *)pawn, (void *)g_x->mgr, g_x->mgr ? ue::cname(g_x->mgr).c_str() : "-");
	if (!g_x->mgr)
		return;
	if (code == g_x->cur)
	{
		if (g_x->back_at && GetTickCount64() >= g_x->back_at)
			g_x->back_at = 0, send_back_visible();
		for (Piece &pc : g_x->sets[code]) // a piece that came later (an equip may finish later)
			if (!pc.comp && (pc.comp = comp_for(pc.cci)) != 0)
				apply(pc), MK_DLOG("moku weapons: piece %p for %s arrived", (void *)pc.comp, ue::oname(pc.cci).c_str());
		return;
	}
	hide_x();
	auto &v = g_x->sets[code];
	if (v.empty())
	{
		if (code == "mrz")
			for (const char *sfx : kMrz)
				v.push_back({ equip(code, sfx), 0, false });
		else
			v.push_back({ equip(code, ""), 0, true });
	}
	for (Piece &pc : v)
		pc.want = single, apply(pc);
	g_x->cur = code;
	g_x->back_at = code == "knm" ? GetTickCount64() + 300 : 0; // a moment after: the piece has its pose by then
}
} // namespace wpn


// ---------------------------------------------------------------- live probe 5 (2026-12-21): the copied character's NUMBER
// Probe 4 + static reading: the fighter update fills the weapon points (fighter +0x1580 table, hit point ids 0x24+; Noctis's
// 0x5E.., Kunimitsu's 0x74..) in branches on fighter +0xD8 (Kunimitsu 0x37 at 0x72863C) - about 80 such tests on +0xD8 and 80 on
// +0xDC in the game code. The copy keeps Jin's 6 there. With the F1 switch on, the copied side's +0xD8 holds the copied character's
// number while copying (put back when off / at the end); +0xDC (what the mod and the pawn side read) stays.
namespace idnum {
std::atomic<bool> g_on{ true }; // Mokujin's character number (dev F1 switch, on = the feature)
struct I { uintptr_t fighter = 0; int orig = -1, written = -1; ULONGLONG next_log = 0; };
I g_is[2];
I *g_i = &g_is[0]; // M1b: per side, set by the entry points
void put(uintptr_t a, int v)
{
	__try { *reinterpret_cast<volatile int *>(a) = v; }
	__except (EXCEPTION_EXECUTE_HANDLER) {}
}
void release_x()
{
	int v = -1;
	if (g_i->fighter && t7::rd(g_i->fighter + 0xD8, v) && v == g_i->written && g_i->orig >= 0)
	{
		put(g_i->fighter + 0xD8, g_i->orig);
		MK_DLOG("moku number: fighter +0xD8 back to %d", g_i->orig);
	}
	g_i->fighter = 0, g_i->orig = g_i->written = -1;
}
void release(int s) { g_i = &g_is[s & 1]; release_x(); }
void tick(int s, uintptr_t p, int ch)
{
	g_i = &g_is[s & 1];
	if (!g_on.load() || ch < 0)
		return release_x();
	if (g_i->fighter != p)
		release_x();
	int v = -1;
	if (!t7::rd(p + 0xD8, v))
		return;
	if (v != ch)
	{
		if (g_i->fighter != p || v != g_i->written)
			g_i->orig = v; // the fight's own number (also after a new fight wrote it again)
		g_i->fighter = p, g_i->written = ch;
		put(p + 0xD8, ch);
		MK_DLOG("moku number: P%d fighter +0xD8 %d -> %d", s + 1, v, ch);
	}
	if (GetTickCount64() >= g_i->next_log)
	{
		g_i->next_log = GetTickCount64() + 2000;
		char line[400];
		int n = 0, at = 0;
		for (int o = 0x1E0; o < 0x380; o += 0x10)
		{
			float f[3] = {};
			t7::safe_copy(f, p + 0x1580 + uintptr_t(o), 12);
			if (f[0] != 0.f || f[1] != 0.f || f[2] != 0.f)
				++n;
			if ((o >= 0x1E0 && o < 0x220) || (o >= 0x330 && o < 0x370))
				at += snprintf(line + at, sizeof line - size_t(at), " %X:(%.0f %.0f %.0f)", o, f[0], f[1], f[2]);
		}
		MK_DLOG("moku number: P%d weapon points set %d / 26:%s", s + 1, n, line);
	}
}
} // namespace idnum


// ---------------------------------------------------------------- live probe 6 (2026-12-21): the copied character's GAME SKELETON
// the research notes "Weapon points come from the character's own GAME SKELETON": the weapon points / attachment joints come from the
// character's mothead\nua\<code>.vbn (+ .nhb). A fighter's motion holder (P1 exe+0x35037E0, P2 exe+0x3509090) keeps the file data at
// +0xC20 (vbn) / +0xC28 (nhb) / +0xC30 (swing); 0x771240(holder) builds the skeleton from them (0x771630: skeleton objects +0x3D8 /
// +0x3E0 / +0x3E8 of the motion part holder+0x820, a new bone buffer of count x 0xA0 at motion +0x28 - it stops the game on purpose if
// one is still there - then 0x771300 slots + 0x77E980 joint table). With the F1 switch on: the copied side gets the copied character's
// files; the old bone buffer is detached and left allocated (anything still reading it reads valid memory); the files stay loaded.
namespace skel {
// 0 off, 1 = the copied character's whole skeleton (6c: kunai / dagger hit; the model would follow its proportions),
// 2 = (7, the author's wish: Mokujin keeps his own skeleton) the fighter's OWN skeleton file + the copied character's attachment
//     (ATH) bones APPENDED after all its bones - body / face / helper slots and proportions stay the fighter's own; the appended bones
//     are outside the file's ATH range, so the game's joint table builder 0x77E980 is run once more over just them (header +0x0C /
//     +0x10 pointed at them for that call, then put back).
std::atomic<int> g_mode{ 2 }; // own + weapon bones by default for the Mokujin tests (author 2026-12-21)
// probe 6c: kSetup = the holder's FULL setup 0x7683C0 (what 0x785960, the game's own "set skeleton", runs after storing the files):
// skeleton (0x771240) + the 22-body-slot pose arrays +0xC40 / +0x1A00 from the new bone buffer + 0x766210 (+0x2FC0) + holder +0xC38 = 1.
// 6b ran only 0x771240: the pose arrays kept the old skeleton's pose = the copy was drawn ~1.2 m too high.
constexpr uintptr_t kHolder[2] = { 0x35037E0, 0x3509090 }, kSetup = 0x7683C0, kJoints = 0x77E980;
struct Files { std::vector<uint8_t> vbn, nhb; int own_n = 0, extra = 0; };
std::map<int, std::unique_ptr<Files>> g_files; // never freed: the game keeps pointers into them
// M1b: per side (two Mokujins), set by the entry points
struct K
{
	uintptr_t holder = 0;
	uint64_t orig_vbn = 0, orig_nhb = 0;
	int on_ch = -1;       // whose skeleton the side has now (-1 = its own)
	int on_mode = 0;
	uint64_t on_vbn = 0;  // the file data the side has from us
	ULONGLONG check_at = 0; // 1 s after a swap: log the bone positions (the author saw Jin float)
	int side_on = -1;
};
K g_ks[2];
K *g_k = &g_ks[0];
void log_pos(int side)
{
	char line[512];
	int at = 0;
	for (int k = 0; k < 2; ++k)
	{
		const uintptr_t h = t7::exe_base() + (k ? 0x3509090 : 0x35037E0);
		const uint64_t buf = ue::q(h + 0x820 + 0x28);
		at += snprintf(line + at, sizeof line - size_t(at), " | P%d%s", k + 1, k == side ? " (copy)" : "");
		for (int slot : { 0, 1, 3, 19 })
		{
			float f[3] = {};
			if (buf)
				t7::safe_copy(f, uintptr_t(buf) + uintptr_t(slot) * 0xA0 + 0x70, 12);
			at += snprintf(line + at, sizeof line - size_t(at), " %d:(%.0f %.0f %.0f)", slot, f[0], f[1], f[2]);
		}
	}
	MK_DLOG("moku skeleton: bone positions (slots 0, 1, 3, 19)%s", line);
}
const Files *files(int ch)
{
	auto it = g_files.find(ch);
	if (it != g_files.end())
		return it->second.get();
	const std::string c = code(ch);
	const std::string fv = kMothead + "nua/" + c + ".vbn", fn = kMothead + "nua/" + c + ".nhb"; // v2.0c: through the game (above)
	if (!c.empty() && (waiting(gfile::status(fv)) || waiting(gfile::status(fn))))
		return nullptr; // still being read: the caller tries again next frame
	auto f = std::make_unique<Files>();
	static std::set<int> told;
	if (c.empty() || !gfile::take(fv, f->vbn) || !gfile::take(fn, f->nhb) || f->vbn.size() < 0x20 ||
		memcmp(f->vbn.data(), " NBV", 4) != 0 || memcmp(f->nhb.data(), " BHN", 4) != 0)
		return told.insert(ch).second ? logf("moku skeleton: %s.vbn / .nhb could not be read", c.c_str()) : void(), nullptr;
	return (g_files[ch] = std::move(f)).get();
}
// mode 2: own file + weapon (ATH) bones the own file lacks, appended (records, then rest poses, 0x4C / 0x24 a bone).
// 8b: the appended list only GROWS within a fight (every copied character's missing ATH bones in pick order, a name once): slots
// never move or vanish, so weapon pieces (probe 8, bones by slot) stay valid - 8 crashed (0x249DC7A, the anim node) when Paul's
// pick dropped the skeleton from 191 to 177 bones under Noctis's pieces. A pick that adds nothing keeps the skeleton as it is.
struct Extra { std::string name, parent; uint8_t rec[0x4C], pose[0x24]; };
constexpr int kPadTo = 48; // 8g: weapon slots after the own bones, always (Noctis needs 20, Yoshimitsu 18)
std::vector<Extra> g_acc;
int g_acc_own = -1, g_acc_files = 0;
const Files *g_acc_file = nullptr;
const Files *hybrid(int own, int ch)
{
	// 8d: per copied character again (own + ITS weapon bones, always the same order): same-named weapon bones differ between characters
	// (Kunimitsu's ATH_R_weapon002 hangs off the hip, Noctis's off the right hand; other offsets differ too), so 8b/c's shared list gave
	// Noctis her versions. A character's pieces find their bones in the same slots each time; other characters' pieces are stopped.
	const int key = 1000 + int(g_k - g_ks) * 100000 + own * 100 + ch; // M1b: per side - two fighters never share one skeleton file
	if (auto it = g_files.find(key); it != g_files.end())
		return it->second.get();
	g_acc.clear(), g_acc_file = nullptr, g_acc_own = own;
	const Files *a = files(own), *b = files(ch);
	if (!a || !b)
		return nullptr;
	const auto u32 = [](const std::vector<uint8_t> &v, size_t o) { uint32_t x = 0; memcpy(&x, v.data() + o, 4); return x; };
	const uint32_t n = u32(a->vbn, 8), bn = u32(b->vbn, 8), bbody = u32(b->vbn, 0xC), bath = u32(b->vbn, 0x10);
	if (a->vbn.size() != 0x1C + size_t(n) * (0x4C + 0x24) || b->vbn.size() != 0x1C + size_t(bn) * (0x4C + 0x24) || bbody + bath > bn)
		return logf("moku skeleton: unexpected .vbn sizes (%s / %s) - no weapon bones", code(own).c_str(), code(ch).c_str()), nullptr;
	const auto rec = [](const std::vector<uint8_t> &v, uint32_t i) { return v.data() + 0x1C + size_t(i) * 0x4C; };
	const auto nm = [&](const std::vector<uint8_t> &v, uint32_t i) { return std::string(reinterpret_cast<const char *>(rec(v, i)), strnlen(reinterpret_cast<const char *>(rec(v, i)), 0x40)); };
	std::map<std::string, int> idx; // name -> slot in the result
	for (uint32_t i = 0; i < n; ++i)
		idx[nm(a->vbn, i)] = int(i);
	for (size_t k = 0; k < g_acc.size(); ++k)
		idx[g_acc[k].name] = int(n + k);
	size_t added = 0;
	const size_t pb = 0x1C + size_t(bn) * 0x4C;
	for (uint32_t i = bbody; i < bbody + bath; ++i)
	{
		const std::string bnm = nm(b->vbn, i);
		if (idx.count(bnm))
			continue;
		Extra e;
		e.name = bnm;
		memcpy(e.rec, rec(b->vbn, i), 0x4C);
		memcpy(e.pose, b->vbn.data() + pb + size_t(i) * 0x24, 0x24);
		int32_t par = 0;
		memcpy(&par, e.rec + 0x44, 4);
		if (par >= int32_t(bbody) && uint32_t(par) < bn)
			e.parent = nm(b->vbn, uint32_t(par)); // a parent among the attachment bones: linked by name
		idx[bnm] = int(n + g_acc.size());
		g_acc.push_back(e), ++added;
	}
	if (!added && g_acc_file)
		return g_acc_file;
	auto f = std::make_unique<Files>();
	f->nhb = a->nhb, f->own_n = int(n), f->extra = int(g_acc.size());
	// 8g: padded to the SAME bone count for every copied character (unused slots = "moku_pad_NN" off the root): a hidden piece of an
	// earlier pick reads its slots on "reset position" - Yoshimitsu (195) -> Negan (180) crashed at exe+0x249DC7A like probe 8
	const uint32_t total = n + uint32_t((std::max)(g_acc.size(), size_t(kPadTo)));
	f->vbn.assign(0x1C + size_t(total) * (0x4C + 0x24), 0);
	memcpy(f->vbn.data(), a->vbn.data(), 0x1C);
	memcpy(f->vbn.data() + 8, &total, 4);
	memcpy(f->vbn.data() + 0x1C, a->vbn.data() + 0x1C, size_t(n) * 0x4C);
	const size_t pa = 0x1C + size_t(n) * 0x4C, po = 0x1C + size_t(total) * 0x4C;
	memcpy(f->vbn.data() + po, a->vbn.data() + pa, size_t(n) * 0x24);
	for (size_t k = 0; k < g_acc.size(); ++k)
	{
		uint8_t *r = f->vbn.data() + 0x1C + (n + k) * 0x4C;
		memcpy(r, g_acc[k].rec, 0x4C);
		if (!g_acc[k].parent.empty())
		{
			const int32_t par = idx.count(g_acc[k].parent) ? idx[g_acc[k].parent] : 0;
			memcpy(r + 0x44, &par, 4);
		}
		memcpy(f->vbn.data() + po + (n + k) * 0x24, g_acc[k].pose, 0x24);
	}
	for (uint32_t k = n + uint32_t(g_acc.size()); k < total; ++k)
	{
		uint8_t *r = f->vbn.data() + 0x1C + size_t(k) * 0x4C;
		memcpy(r, a->vbn.data() + 0x1C, 0x4C); // the root's record: new name, parent root, own hash
		memset(r, 0, 0x40);
		snprintf(reinterpret_cast<char *>(r), 0x40, "moku_pad_%02u", k - n);
		const int32_t par = 0;
		const uint32_t hash = 0x6D6B0000u + k;
		memcpy(r + 0x44, &par, 4), memcpy(r + 0x48, &hash, 4);
		memcpy(f->vbn.data() + po + size_t(k) * 0x24, a->vbn.data() + pa, 0x24);
	}
	MK_DLOG("moku skeleton: %s's own skeleton + %zu weapon bones (%zu new from %s; %u bones)", code(own).c_str(), g_acc.size(), added, code(ch).c_str(), total);
	g_acc_file = f.get();
	return (g_files[key] = std::move(f)).get();
}
bool joints_guarded(uintptr_t motion)
{
	__try { gb::fn<void(__fastcall *)(uintptr_t)>(kJoints)(motion); return true; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// after the setup with a hybrid file: the joint table entries of the appended bones
void extend_joints(uintptr_t holder, const Files *f)
{
	if (!f->extra)
		return;
	const uintptr_t motion = holder + 0x820;
	uint8_t *hdr = reinterpret_cast<uint8_t *>(uintptr_t(ue::q(uintptr_t(ue::q(motion + 0x3D8)))));
	if (hdr != f->vbn.data())
		return void(logf("moku skeleton: the skeleton block is not our file - joints not extended"));
	uint32_t body = 0, ath = 0;
	memcpy(&body, hdr + 0xC, 4), memcpy(&ath, hdr + 0x10, 4);
	const int j0 = 0;
	(void)j0;
	const uint32_t at = uint32_t(f->own_n), cnt = uint32_t(f->extra);
	memcpy(hdr + 0xC, &at, 4), memcpy(hdr + 0x10, &cnt, 4);
	const bool ok = joints_guarded(motion);
	memcpy(hdr + 0xC, &body, 4), memcpy(hdr + 0x10, &ath, 4);
	MK_DLOG("moku skeleton: joint table extended over the %d appended bones%s", f->extra, ok ? "" : " - FAILED");
}
int bone_count(uintptr_t holder)
{
	const uint64_t x = ue::q(holder + 0x820 + 0x3D8);
	int n = -1;
	if (x)
		t7::rd(uintptr_t(ue::q(x)) + 8, n);
	return n;
}
int joints(uintptr_t holder)
{
	int n = 0;
	for (int i = 0; i < 113; ++i)
		n += ue::q(holder + 0x820 + 0x30 + uintptr_t(i) * 8) != 0;
	return n;
}
bool setup_guarded(uintptr_t holder)
{
	__try
	{
		*reinterpret_cast<uint64_t *>(holder + 0x820 + 0x28) = 0; // detach (left allocated)
		// what the motion part's constructor (0x7609C0) clears and the setup only fills when empty: the joint table +0x30..+0x3B8
		// (pointers into the bone buffer; a per-frame pass 0x775950 recomputes 10 of them - stale ones = the previous skeleton's slots)
		// and the named-bone indices +0x3C0 / +0x3C4 / +0x3C8
		memset(reinterpret_cast<void *>(holder + 0x820 + 0x30), 0, 0x3C0 - 0x30);
		*reinterpret_cast<int64_t *>(holder + 0x820 + 0x3C0) = -1;
		*reinterpret_cast<int32_t *>(holder + 0x820 + 0x3C8) = -1;
		// the rest of the game's release 0x7844F0 (holder reset 0x76D160), without freeing: the old objects stay allocated
		*reinterpret_cast<uint64_t *>(holder + 0x820 + 0x3D8) = 0;
		*reinterpret_cast<uint64_t *>(holder + 0x820 + 0x3E0) = 0;
		*reinterpret_cast<uint64_t *>(holder + 0x820 + 0x3E8) = 0;
		*reinterpret_cast<uint8_t *>(holder + 0x820 + 0x3D4) = 0;
		*reinterpret_cast<uint8_t *>(holder + 0xC38) = 0;
		gb::fn<void(__fastcall *)(uintptr_t)>(kSetup)(holder);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool put(uintptr_t holder, uint64_t vbn, uint64_t nhb, const char *what)
{
	const int n0 = bone_count(holder);
	const uint64_t old_buf = ue::q(holder + 0x820 + 0x28);
	uint64_t *v = reinterpret_cast<uint64_t *>(holder + 0xC20), *h = reinterpret_cast<uint64_t *>(holder + 0xC28);
	*v = vbn, *h = nhb;
	const ULONGLONG t0 = GetTickCount64();
	const bool ok = setup_guarded(holder);
	MK_DLOG("moku skeleton: %s - bones %d -> %d, joints %d, bone buffer %p -> %p (old one left allocated)%s, %llu ms", what, n0, bone_count(holder),
		joints(holder), (void *)old_buf, (void *)ue::q(holder + 0x820 + 0x28), ok ? "" : " - THE SETUP FAILED", GetTickCount64() - t0);
	return ok && bone_count(holder) > 0;
}
void release_x()
{
	uint64_t cur = 0; // only inside the fight that has our skeleton (else the game builds its own next time)
	const bool fight = g_k->side_on >= 0 && t7::rd(boss::fighter_at(g_k->side_on) + 0x1520, cur) && cur;
	// v2.0c crash fix (author's test 2026-12-27: Mokujin VS, then Practice as Josie - the side was seen to stop playing Mokujin
	// only once the Practice fight was loading): put back only while OUR skeleton is still on the holder. A new fight builds the
	// side's own skeleton there; writing the old fight's pointers (freed) over it = garbage bones (179 -> -218103808) and the
	// engine's fatal error. The same test tick() makes before each swap.
	const bool ours = g_k->holder && g_k->on_ch >= 0 && ue::q(g_k->holder + 0xC20) == g_k->on_vbn;
	if (fight && ours && g_k->orig_vbn)
	{
		// 8g: weapon pieces still on the pawn (hidden) need the padded bone count - own skeleton + padding then, not the original
		int own = -1;
		t7::rd(boss::fighter_at(g_k->side_on) + 0xDC, own);
		const Files *pf = !wpn::g_w[g_k->side_on & 1].sets.empty() && own >= 0 ? hybrid(own, own) : nullptr;
		if (pf)
			put(g_k->holder, uint64_t(uintptr_t(pf->vbn.data())), uint64_t(uintptr_t(pf->nhb.data())), "own skeleton + padding (weapon pieces stay)");
		else
			put(g_k->holder, g_k->orig_vbn, g_k->orig_nhb, "back to the fighter's own skeleton");
	}
	g_k->holder = 0, g_k->orig_vbn = g_k->orig_nhb = g_k->on_vbn = 0, g_k->on_ch = -1, g_k->on_mode = 0;
}
void release(int s) { g_k = &g_ks[s & 1]; release_x(); }
// game thread, in a fight; ch = the copied character (-1 = none)
void tick(int side, int ch)
{
	if (side < 0 || side > 1)
		return;
	g_k = &g_ks[side];
	const int mode = g_mode.load();
	if (mode <= 0 || ch < 0)
		return release_x();
	if (g_k->check_at && GetTickCount64() >= g_k->check_at)
		g_k->check_at = 0, log_pos(side);
	const uintptr_t holder = t7::exe_base() + kHolder[side];
	if (g_k->holder && g_k->holder != holder)
		release_x();
	if (g_k->on_ch >= 0 && ue::q(holder + 0xC20) != g_k->on_vbn)
		g_k->on_ch = -1, g_k->orig_vbn = 0; // a new fight built the side's skeleton again: this is the fight's own
	if (ch == g_k->on_ch && mode == g_k->on_mode)
		return;
	int own = -1;
	t7::rd(boss::fighter_at(side) + 0xDC, own); // the fighter's own character (+0xD8 may hold the copied number, probe 5)
	if (bone_count(holder) <= 0)
		return; // 8d: the fight is still loading (8c's swap during loading failed and the pieces came before the weapon bones)
	const Files *f = mode == 2 ? hybrid(own, ch) : files(ch);
	if (!f)
		return;
	if (g_k->on_ch >= 0 && g_k->on_vbn == uint64_t(uintptr_t(f->vbn.data())))
	{
		g_k->on_ch = ch, g_k->on_mode = mode; // 8b: the skeleton already has every bone this pick needs
		return;
	}
	if (g_k->on_ch < 0)
		g_k->holder = holder, g_k->orig_vbn = ue::q(holder + 0xC20), g_k->orig_nhb = ue::q(holder + 0xC28);
	char what[64];
	snprintf(what, sizeof what, mode == 2 ? "own skeleton + %s's weapon bones" : "%s's skeleton", code(ch).c_str());
	if (!put(holder, uint64_t(uintptr_t(f->vbn.data())), uint64_t(uintptr_t(f->nhb.data())), what))
		return; // 8d: not counted (tried again next frame); the weapon pieces wait for it
	if (mode == 2)
		extend_joints(holder, f);
	MK_DLOG("moku skeleton: joints now %d", joints(holder));
	g_k->on_ch = ch, g_k->on_mode = mode, g_k->on_vbn = uint64_t(uintptr_t(f->vbn.data())), g_k->side_on = side, g_k->check_at = GetTickCount64() + 1000;
	log_pos(side);
}
// no fight: the game made / will make the skeleton anew; forget ours (the files stay)
// 8d: the side has the skeleton for ch now (the weapon pieces are made only then)
bool ready(int side, int ch)
{
	g_k = &g_ks[side & 1];
	const uintptr_t holder = t7::exe_base() + kHolder[side & 1];
	return g_k->on_ch == ch && g_k->on_vbn && ue::q(holder + 0xC20) == g_k->on_vbn && bone_count(holder) > 0;
}
void forget(int s) { g_ks[s & 1] = K{}, g_acc.clear(), g_acc_file = nullptr, g_acc_own = -1; }
} // namespace skel

// ---------------------------------------------------------------- M1 (2026-12-21): the REAL Mokujin - his cell on Character Select
// Author 2026-12-21: his tile = the top row's right end, the cell after Lidia (row 1 col 17, S5 probe C's cell); hidden until 15 Ghost
// Tournament wins (progress.txt mokujin_unlocked), always there in dev builds; the player may pick him in every offline mode (Arcade, VS,
// Treasure, Practice, Team Battle, Survival, Ghost Tournament, Ghost Battle); the CPU / Ghosts / the Practice dummy never get him; never
// online. The cell holds JIN's id (6): the fight is Jin's (his hurt areas, Mokujin's design) and Jin's portraits are the placeholder art the
// author asked for. Which pick is Mokujin = the cell index the side confirmed on (+0x4B8), not the character id.
// Planting: the screen's set-up 0x4805C0(obj, ctx) reads the grid ONCE for its rows' bounds (the research notes 11.2) - the cell is written at its
// start and taken out again at every set-up that must not show him (online, not unlocked).
namespace sel {
constexpr uintptr_t kSetup = 0x4805C0, kSelMgr = 0x34CE810, kGridW = 0x34D65B8, kLobbyId = 0x34CEEF8;
constexpr int kBase = 6, kRow = 1, kCol = 17, kEmpty = 0xFF;
std::atomic<bool> g_pick[2]{ false, false }; // that side's confirmed pick is Mokujin (the select's last state; kept for the fights after it)
int g_cell = -1;                              // the planted cell's index (row * W + col) on the current screen, -1 = not planted
uintptr_t g_p40 = 0, g_p58 = 0;               // the planted row arrays (grids +0x40 / +0x58)
uint8_t g_last[2][4] = {};                    // log: +4FC / +4FE / cell / char per side as last logged
bool g_last_moku[2] = {};                     // the side's last confirmed pick (this game session) was Mokujin - the starting cursor
thread_local int t_start = -1;                // the side whose starting cursor 0x47FC90 is placing (-1 = another search)
#ifndef T7_PUBLIC
std::atomic<bool> g_dev_always{ true }; // dev F1 "Mokujin always unlocked": normally on (was off for the unlock-gate test, 2026-12-22)
#endif
// his cell + his Simple Select entry exist only once he is unlocked (author: Ghost Tournament won 15 times = unlocks.hpp reward 15)
bool unlocked()
{
#ifndef T7_PUBLIC
	if (g_dev_always.load())
		return true;
#endif
	return modes::get_int("mokujin_unlocked", 0) == 1 || modes::get_int("tourney_rewards", 0) >= 15; // (as unlk::moku_unlocked: the counter unlocks him too)
}
bool online_now()
{
	int mode = 0;
	uint64_t lobby = 0;
	t7::rd(t7::exe_base() + t7::kGameMode, mode), t7::rd(t7::exe_base() + kLobbyId, lobby);
	return mode == t7::kModeOnline || lobby != 0;
}
bool row_arrays(uintptr_t &p40, uintptr_t &p58)
{
	uint64_t mgr = 0, a = 0, b = 0;
	p40 = p58 = 0;
	if (!t7::rd(t7::exe_base() + kSelMgr, mgr) || !mgr || !t7::rd(mgr + 0x40, a) || !t7::rd(mgr + 0x58, b) || !a || !b)
		return false;
	return t7::rd(a + 0x18 * kRow, p40) && t7::rd(b + 0x18 * kRow, p58) && p40 && p58;
}
void unplant(const char *why)
{
	uintptr_t p40 = 0, p58 = 0;
	int a = -1, b = -1;
	if (row_arrays(p40, p58) && t7::rd(p40 + 4 * kCol, a) && t7::rd(p58 + 4 * kCol, b) && a == kBase && b == kBase)
	{
		*reinterpret_cast<volatile int *>(p40 + 4 * kCol) = kEmpty, *reinterpret_cast<volatile int *>(p58 + 4 * kCol) = kEmpty;
		logf("moku select: his cell (row %d col %d) emptied - %s", kRow, kCol, why);
	}
	g_cell = -1, g_p40 = g_p58 = 0;
}
void plant()
{
	uintptr_t p40 = 0, p58 = 0;
	int a = -1, b = -1, w = 19;
	t7::rd(t7::exe_base() + kGridW, w);
	if (!row_arrays(p40, p58) || !t7::rd(p40 + 4 * kCol, a) || !t7::rd(p58 + 4 * kCol, b))
		return logf("moku select: no Character Select grid - Mokujin not shown");
	if (a != kEmpty && a != kBase)
		return logf("moku select: row %d col %d holds char %d (not empty) - Mokujin not shown", kRow, kCol, a);
	int left = -1;
	t7::rd(p40 + 4 * (kCol - 1), left);
	*reinterpret_cast<volatile int *>(p40 + 4 * kCol) = kBase, *reinterpret_cast<volatile int *>(p58 + 4 * kCol) = kBase;
	g_cell = kRow * w + kCol, g_p40 = p40, g_p58 = p58;
	logf("moku select: Mokujin's cell planted at row %d col %d (cell %d, char %d = Jin's fight; left of it char %d)", kRow, kCol, g_cell, kBase, left);
}
void (*g_cs_frame)(uintptr_t obj, int side) = nullptr; // moku_rank.hpp: his rank hidden on Character Select (every frame and side)
void (*g_cs_setup)() = nullptr;                        // ... a new Character Select
using SetupFn = void(__fastcall *)(uintptr_t, uintptr_t);
SetupFn g_setup_orig = nullptr;
void __fastcall setup_hook(uintptr_t obj, uintptr_t ctx)
{
	if (g_cs_setup)
		g_cs_setup();
	g_pick[0] = g_pick[1] = false;
	memset(g_last, 0xEE, sizeof g_last);
	if (online_now())
		unplant("online");
	else if (!unlocked())
		unplant("not unlocked");
	else
		plant();
	g_setup_orig(obj, ctx);
}
bool on_cell(uintptr_t obj, int side)
{
	int cell = -1, ch = -1;
	t7::rd(obj + side * 0x440 + 0x4B8, cell), t7::rd(obj + side * 0x440 + 0x508, ch);
	return g_cell >= 0 && cell == g_cell && ch == kBase;
}
// every frame and side (team_select.hpp side_hook)
void side_cb(uintptr_t obj, int side)
{
	uint8_t player = 0, conf = 0;
	int cell = -1, ch = -1;
	const uintptr_t b = obj + side * 0x440;
	t7::rd(b + 0x4FC, player), t7::rd(b + 0x4FE, conf), t7::rd(b + 0x4B8, cell), t7::rd(b + 0x508, ch);
	const bool m = conf == 1 && on_cell(obj, side);
	if (m != g_pick[side].load())
		logf("moku select: side %d %s Mokujin (cell %d, +4FC %u)", side, m ? "picked" : "no longer picks", cell, player);
	g_pick[side] = m;
	if (conf == 1)
		g_last_moku[side] = m;
	const uint8_t now[4] = { player, conf, uint8_t(cell), uint8_t(ch) };
	if (g_cell >= 0 && memcmp(now, g_last[side], 4) != 0 && (cell == g_cell || g_last[side][2] == uint8_t(g_cell)))
		MK_DLOG("moku select: side %d +4FC %u confirmed %u cell %d char %d", side, player, conf, cell, ch);
	memcpy(g_last[side], now, 4);
	if (g_cs_frame)
		g_cs_frame(obj, side);
}
// ---- the starting cursor (author 2026-12-23): the game remembers only a character id (Jin's for both) and finds its cell with
// 0x482D70(&col, &row, char, flag), a row-by-row scan from the top: his cell (row 1) comes before Jin's own (rows 2 / 3), so a
// player whose last character was Jin started on Mokujin. Now Jin's id finds Jin's own cell - unless the side's last pick in this
// game session was Mokujin (author's choice; the save itself only says Jin): then the screen's starting cursor (0x47FC90(obj, ?, side),
// stored at +0x4B0 / +0x4B4) starts on his cell. The other callers (0x484D04, 0x485D73, 0x485E3F) always get Jin's own cell.
constexpr uintptr_t kStartCursor = 0x47FC90, kFindCell = 0x482D70, kRows = 0x32A5E0, kCellChar = 0x320060;
using StartFn = void(__fastcall *)(uintptr_t, uintptr_t, int);
StartFn g_start_orig = nullptr;
void __fastcall start_hook(uintptr_t obj, uintptr_t a, int side)
{
	t_start = side & 1;
	g_start_orig(obj, a, side);
	t_start = -1;
}
using FindFn = bool(__fastcall *)(int *, int *, int, uint8_t);
FindFn g_find_orig = nullptr;
bool __fastcall find_hook(int *col, int *row, int ch, uint8_t flag)
{
	uintptr_t mgr = 0;
	if (ch != kBase || g_cell < 0 || !col || !row || !t7::rd(t7::exe_base() + kSelMgr, mgr) || !mgr)
		return g_find_orig(col, row, ch, flag);
	if (t_start >= 0 && g_last_moku[t_start])
	{
		*col = kCol, *row = kRow;
		logf("moku select: side %d starts on Mokujin's cell (his pick last time)", t_start);
		return true;
	}
	const int rows = gb::fn<int(__fastcall *)(uintptr_t)>(kRows)(mgr);
	for (int r = 0; r < rows; ++r)
		for (int c = 0; c < 19; ++c) // the game's own scan, his cell left out
			if (!(r == kRow && c == kCol) && gb::fn<int(__fastcall *)(uintptr_t, int, int, uint8_t)>(kCellChar)(mgr, c, r, flag) == ch)
			{
				*col = c, *row = r;
				if (t_start >= 0)
					logf("moku select: side %d starts on Jin's own cell (row %d col %d), not Mokujin's", t_start, r, c);
				return true;
			}
	return g_find_orig(col, row, ch, flag);
}
// a pick about to be made (team_select.hpp avail_hook): true = refused (the game's own error sound)
// a cursor that picks for the CPU / a Ghost / the Practice dummy (nullptr = a player's own): why, for the log. Also used by moku_rank
// (2026-12-23: its rank / win counter "shown again" on the VS Ghost CPU team's cursor brought up a player panel 'NOT_LOGGED_IN')
const char *cpu_cursor(uintptr_t obj, int side)
{
	uint8_t player = 1;
	t7::rd(obj + side * 0x440 + 0x4FC, player);
	if (!player)
		return "the CPU / dummy / Ghost cursor: +4FC 0";
	// Team Battle VS Ghost (author 2026-12-23): the player also drives the CPU team's cursor (+4FC 1, the Practice dummy flow, battle
	// type Ghost Battle) - that team is the CPU's
	if (teamsel::g_cpu && teamsel::g_live && side != teamsel::g_player)
		return "Team Battle VS Ghost: the CPU team's pick";
	// VS Ghost Opponent: the CPU's side; Ghost VS Ghost: both sides (author 2026-12-24: never a Ghost's character - vs_ghost.hpp)
	if (const int ext = teamsel::g_cpu_side_ext ? teamsel::g_cpu_side_ext() : -1; ext == 2 || ext == side)
		return ext == 2 ? "Ghost VS Ghost: a Ghost's pick" : "VS Ghost Opponent: the CPU's pick";
	// Practice: the dummy's cursor reads +4FC 1 like a player's (M1 test 2026-12-22); the dummy is picked AFTER the player confirmed,
	// so a pick there while the other side has confirmed is the dummy's (author 2026-12-22: the CPU / dummy never get Mokujin)
	uint8_t other_done = 0;
	if (t7::read_global(t7::kBattleType) == t7::kBattlePractice && t7::rd(obj + (side ^ 1) * 0x440 + 0x4FE, other_done) && other_done)
		return "Practice: the dummy's pick";
	return nullptr;
}
bool refuse(uintptr_t obj, int side, int ch)
{
	if (!on_cell(obj, side))
		return false;
	if (const char *why = cpu_cursor(obj, side))
		return logf("moku select: side %d - Mokujin refused (%s)", side, why), true;
	// M1b (author 2026-12-22): two Mokujins in VS Battle (two players, each side its own copy); elsewhere still one (the other side
	// there is the CPU / a Ghost / the dummy, or a Team Battle team)
	if (g_pick[side ^ 1].load() && t7::read_global(t7::kBattleType) != t7::kBattleVs)
		return logf("moku select: side %d - Mokujin refused (the other side already plays him; two only in VS)", side), true;
	if (online_now())
		return logf("moku select: side %d - Mokujin refused (online)", side), true;
	(void)ch;
	return false;
}
// is battle side bs Mokujin in this fight? A Team Battle run: the current member's pick; else the select's last pick
bool is_moku(int bs)
{
	if (teamhud::active())
	{
		const modes::Team &t = modes::g_team;
		const int tm = t.team_of[bs & 1];
		const size_t i = size_t(t.at[tm]);
		return i < t.moku[tm].size() && t.moku[tm][i];
	}
	return g_pick[bs & 1].load();
}
void install()
{
	const uintptr_t at = t7::exe_base() + kSetup;
	static const uint8_t pro[] = { 0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56 };
	if (coex::cmp(reinterpret_cast<void *>(at), pro, sizeof pro) != 0 ||
		MH_CreateHook(reinterpret_cast<void *>(at), reinterpret_cast<void *>(&setup_hook), reinterpret_cast<void **>(&g_setup_orig)) != MH_OK ||
		MH_EnableHook(reinterpret_cast<void *>(at)) != MH_OK)
		return logf("moku select: Character Select set-up hook OFF (unexpected code) - no Mokujin cell");
	teamsel::g_side_cb = &side_cb, teamsel::g_refuse = &refuse, teamsel::g_moku_cell = &on_cell;
	{
		const uintptr_t st = t7::exe_base() + kStartCursor, fd = t7::exe_base() + kFindCell;
		static const uint8_t pst[] = { 0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x56, 0x41, 0x55, 0x41, 0x57 };
		static const uint8_t pfd[] = { 0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20 };
		const bool ok = !coex::cmp(reinterpret_cast<void *>(st), pst, sizeof pst) && !coex::cmp(reinterpret_cast<void *>(fd), pfd, sizeof pfd) &&
			MH_CreateHook(reinterpret_cast<void *>(st), reinterpret_cast<void *>(&start_hook), reinterpret_cast<void **>(&g_start_orig)) == MH_OK &&
			MH_CreateHook(reinterpret_cast<void *>(fd), reinterpret_cast<void *>(&find_hook), reinterpret_cast<void **>(&g_find_orig)) == MH_OK &&
			MH_EnableHook(reinterpret_cast<void *>(st)) == MH_OK && MH_EnableHook(reinterpret_cast<void *>(fd)) == MH_OK;
		if (!ok)
			logf("moku select: starting-cursor hooks OFF (unexpected code) - the cursor may start on his cell for Jin");
	}
	logf("moku select: ready (his cell = row %d col %d, %s)", kRow, kCol, unlocked() ? "shown" : "hidden until unlocked");
}
} // namespace sel

// M1b: the sides Mokujin plays now - the real picks (offline, the fighter is Jin; two in VS), else the dev F1 test side
void active(bool a[2])
{
	a[0] = a[1] = false;
	if (secret::g_boss_fight || !boss::offline_fight())
		return;
	for (int s = 0; s < 2; ++s)
	{
		int own = -1;
		a[s] = sel::is_moku(s) && t7::rd(boss::fighter_at(s) + 0xDC, own) && own == sel::kBase;
	}
	if (!a[0] && !a[1])
		if (const int t = g_side.load(); t == 0 || t == 1)
			a[t] = true;
}

struct SideState
{
	bool new_fight = true; // Practice: one copy per session (author 2026-12-21) - a new one at the next fight's start
	int fresh_frames = 0;  // Practice: frames the fighter has held a moveset that is not one of ours (a fresh fight loaded)
	int reset_wait = -1;   // Practice fix: frames since a Practice copy whose weapon pieces still need the game's reset (-1 = none)
	int pieces_frames = 0; // ... and since all its pieces exist
};
SideState g_ss[2];

// ---- Practice fix (author's go 2026-12-22): Practice's copy is made ~20 frames after the fight's load, AFTER the game's load-time
// per-fighter reset, so a weapon piece made then keeps its rest pose (Yoshimitsu's sword sheathed) until "reset position" - the same
// cause as at a round's start (the research notes 15.23). Practice has no later reset to make the copy before, so once the copy's pieces exist the
// game's own per-fighter reset exe+0x746AD0(fighter, 0) runs ONCE on Mokujin's fighter - what the game itself does to one fighter in its
// update when the fighter's moveset changed (exe+0x74C8DD, flag 0), and what "reset position" does to both (0x721FD3 / 0x723D63).
constexpr uintptr_t kFighterReset = 0x746AD0;
using ResetFn = void(__fastcall *)(uintptr_t fighter, uint32_t flag);
// (2026-12-22: a dev log hook on it showed the order while the fix was tested - the game's own resets in Practice are the dummy's, from
// exe+0x74C8E2's caller; removed once the fix was accepted)
void fighter_reset(uintptr_t fighter)
{
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x18 };
	const uintptr_t at = t7::exe_base() + kFighterReset;
	if (coex::cmp(reinterpret_cast<void *>(at), pro, sizeof pro) == 0)
		reinterpret_cast<ResetFn>(at)(fighter, 0);
}
// one side, once a frame in Practice: the reset once the copy's pieces have existed a few frames
void practice_reset_tick(int side, uintptr_t p, int ph)
{
	SideState &st = g_ss[side];
	if (st.reset_wait < 0)
		return;
	const Loaded *gc = g_cur[side];
	if (ph != 21 || !gc)
		return void(st.reset_wait = -1);
	++st.reset_wait;
	const int r = wpn::pieces_ready(side, code(gc->ch));
	if (r < 0)
		return void(st.reset_wait = -1); // no weapon pieces: nothing to put right
	st.pieces_frames = r > 0 ? st.pieces_frames + 1 : 0;
	if (st.pieces_frames >= 3)
	{
		fighter_reset(p);
		st.reset_wait = -1;
		logf("moku: Practice - P%d's copy (%s) got the game's per-fighter reset (its weapon pieces take their pose)", side + 1, code(gc->ch).c_str());
	}
	else if (st.reset_wait > 600)
		st.reset_wait = -1, logf("moku: Practice - P%d's copy (%s): its weapon pieces did not all appear in 10 s - no reset", side + 1, code(gc->ch).c_str());
}

bool is_ours(uint64_t G)
{
	for (auto &l : g_sets)
		if (l->set.G == G)
			return true;
	return false;
}

// one side, once a frame. ready = its fighter has a moveset (out: false while loading / no fight)
void side_tick(int side, bool act, int ph, bool round_pick, bool now, bool &ready)
{
	SideState &st = g_ss[side];
	ready = false;
	if (!act)
	{
		st.new_fight = true; // the next Mokujin fight is a new one (Practice: its own copy)
		st.fresh_frames = 0;
		wpn::hide_all(side);
		idnum::release(side);
		skel::release(side);
		return;
	}
	const uintptr_t p = boss::fighter_at(side);
	uint64_t cur = 0;
	if (!t7::rd(p + 0x1520, cur) || !cur)
	{
		st.new_fight = true;
		st.fresh_frames = 0;
		idnum::release(side);
		skel::forget(side);
		wpn::forget(side);
		return;
	}
	ready = true;
	Loaded *&gc = g_cur[side];
	idnum::tick(side, p, gc ? gc->ch : -1);
	// 8c: pieces are made AFTER the skeleton has their weapon bones (8b made them first: they took their bones from the old skeleton =
	// extra / misplaced blades, Noctis's sword off his hand); they are hidden / stopped BEFORE a skeleton without them goes on
	if (skel::g_mode.load() <= 0 || !gc)
		wpn::hide_all(side);
	skel::tick(side, gc ? gc->ch : -1);
	wpn::tick(side, gc ? gc->ch : -1, skel::g_mode.load(), gc && skel::ready(side, gc->ch));
	bool pick = now || !gc || round_pick;
	// Practice: a fresh fighter (the game's own moveset held 20 frames) = the fight was (re)loaded - Character Select, Stage Select or
	// Simple Select - and gets a NEW copy (author 2026-12-22); a reset keeps the moveset, so it keeps its copy
	st.fresh_frames = (cur && !is_ours(cur)) ? st.fresh_frames + 1 : 0;
	if (ph == 21 && st.fresh_frames >= 20)
		pick = true, logf("moku: Practice - P%d's fight was loaded again (a fresh fighter with its own moveset %p) - a new copy", side + 1,
			reinterpret_cast<void *>(cur));
	// M1 fix (author's test 2026-12-22: Practice always played Jin): after a fight the old fighter stays in memory through Character
	// Select, so Mokujin's side is live there already - the session's copy is picked as he is picked (any phase)
	if (st.new_fight)
		pick = true;
	st.new_fight = false;
	if (pick)
		if (const int ch = pick_char(side); ch >= 0)
		{
			bool pending = false;
			Loaded *const l = load(ch, &pending);
			g_wait[side] = pending ? ch : -1; // v2.0c: still being read - this pick is tried again (above)
			if (l)
			{
				gc = l, l->pick = ++g_picks;
				logf("moku: P%d copies %s (char %d) - battle phase %d", side + 1, code(ch).c_str(), ch, ph);
				st.reset_wait = ph == 21 ? 0 : -1, st.pieces_frames = 0; // Practice fix: its pieces get the game's reset (practice_reset_tick)
				if (g_fx)
					swap_effects(side, ch);
				cur = 0; // put it on now
				plan_ahead(side); // v2.0c: the next copy's files read during this round
			}
		}
	// Practice (phase 21): ours goes on at once over one of ours (a new pick); over the game's own only with the fresh fight's pick above
	// the number the fighter carries while it plays the copy: the copied character's with the number switch on (idnum), else its own (+0xDC).
	// The copy's "am I X" requirements (condition 217 reads +0xD8) must be pointed at it - pointing them at what +0xD8 held when the set went
	// on (Jin's 6, or the LAST copy's number: the author's Blossom Shrine fight 2026-12-22, Noctis's 50 under Dragunov) failed every such
	// move from the next frame on: Dragunov's intro never ended
	int own = -1;
	t7::rd(p + 0xDC, own);
	const int as_char = gc ? (idnum::g_on.load() ? gc->ch : own) : -1;
	if (gc && cur != gc->set.G && (pick || (ph >= 0 && ph <= 4) || (ph == 21 && is_ours(cur))))
	{
		tkm::attach(gc->set, p, "moku", as_char);
		idnum::tick(side, p, gc->ch); // the number in the same frame
	}
	if (gc && as_char >= 0 && gc->set.reqs_for != as_char && cur == gc->set.G)
	{
		MK_DLOG("moku: P%d's copy (%s) - its \"am I this character\" checks pointed at %d -> %d", side + 1, code(gc->ch).c_str(), gc->set.reqs_for, as_char);
		tkm::point_reqs(gc->set, as_char); // the number switch changed (dev F1)
	}
	practice_reset_tick(side, p, ph);
}

// M4 sword fix 3 (author's go 2026-12-22): a later round's copy is made as the game switches to the next round (phase 5 -> 6), BEFORE its own
// round reset - exe+0x6E4490(6) runs the per-fighter reset exe+0x746AD0 for both fighters, which puts the weapon pieces right (the sword was
// sheathed all round when the copy came ~15 ms after it, at the first frame of phase 3; right from the next round). Pick + moveset (first call),
// then the skeleton and the weapon pieces (second call), then the game's reset runs over the new character. The frame tick skips that pick.
bool g_early[2] = {};
void phase_pre(int to)
{
	if (g_last_ph == 5 && (g_act[0].load() || g_act[1].load()))
		MK_DLOG("moku: phase switch to %d from the round's end (the battle phase reads %d)", to, boss::phase());
	// 3b test 2026-12-22: the round-to-round switch is NOT 0x6E4490(3) - the round-end routine exe+0x6E9A40 (gb next_round_hook) tail-jumps
	// to 0x6E4490 with 6 (a short "next round" phase the frame tick never sees: it logs 5 -> 3; or 4), and the round reset runs inside that;
	// the match's end is 0x6E4490(8 / 7) from exe+0x6DE6F7
	// 3c test 2026-12-22: Arcade's round-to-round switch came as 4 (the routine's other branch); both count
	// intro fix (author's VS fight 2026-12-23: P1's King copy stood in its idle with the camera on it until Start): a REMATCH goes from the
	// win pose (8) straight to the intro phase (0, or 1) with the fighters already loaded - the game puts them on their intro choice (alias
	// 0x8000, its cancels pick the intro) in its own switch work, while the frame tick's copy came one frame later: the intro was chosen from
	// the LAST copy's moveset (Eliza's), then the copy put the fighter on King's idle and the intro never ended. Heihachi's rematch the same
	// evening got its intro by luck of the order. So a rematch's intro copy is made here too, before the game's work, as a round's is
	// (2nd test 2026-12-23: the Rematch menu runs in battle phase 38; 3rd test: Simple Select's reload went 4 -> 0 with the fighters live
	// throughout - so EVERY switch into the intro (0, or 1 when 0 is left out) from any other phase makes the match's copy here; the switch
	// 0 -> 1 is the same intro going on. Who plays Mokujin is read now (the tick's g_act may be a frame old after Simple Select)
	const bool rematch = (to == 0 || to == 1) && g_last_ph != 0 && g_last_ph != 1;
	bool act[2];
	active(act);
	if (rematch && (act[0] || act[1]))
		MK_DLOG("moku: phase switch to %d (the frame tick last saw %d) - the match's intro", to, g_last_ph);
	if (rematch)
	{
		for (int s = 0; s < 2; ++s)
		{
			if (!act[s])
				continue;
			bool ready = false;
			side_tick(s, true, to, true, false, ready);
			if (!ready)
				continue;
			side_tick(s, true, to, false, false, ready);
			g_early[s] = true;
			MK_DLOG("moku: P%d's intro copy made as the intro phase begins (before the game picks the intro)", s + 1);
		}
		return;
	}
	if ((to != 4 && to != 6) || g_last_ph != 5)
		return; // only the next round of a match, straight from the round's end (not the intro, the match's end, Practice)
	for (int s = 0; s < 2; ++s)
	{
		if (!g_act[s].load())
			continue;
		bool ready = false;
		side_tick(s, true, 5, true, false, ready);
		if (!ready)
			continue;
		side_tick(s, true, 5, false, false, ready);
		g_early[s] = true;
		MK_DLOG("moku: P%d's round copy made as the round call begins (before the game's round reset)", s + 1);
	}
}

// game thread, once a frame (gbmenu.hpp native_tick, g_dev_game_tick)
void tick()
{
	mis::tick();
	evlog::tick();
	bool a[2];
	active(a);
	for (int s = 0; s < 2; ++s)
		if (a[s] != g_act[s].load())
			logf("moku: P%d %s Mokujin (%s)", s + 1, a[s] ? "plays" : "no longer plays", !a[s] ? "-" : sel::is_moku(s) ? "picked on his cell" : "dev test");
	g_act[0] = a[0], g_act[1] = a[1];
	// v2.0c: each side's first copy is chosen and its files read as soon as Mokujin is unlocked - not when he is seen playing:
	// that comes as the fight starts, and the author's first test (2026-12-27) then got Eddy's files 3 s into the intro phase,
	// after the game had chosen the intro from Mokujin's own moveset (his idle with the intro camera, never ending)
	const bool open = sel::unlocked();
	for (int s = 0; s < 2; ++s)
		if ((a[s] || open) && g_ahead[s] < 0 && g_wait[s] < 0)
			plan_ahead(s);
	const int ph = boss::phase();
	// the match's picks, once a frame for both sides. probe 11 (author 2026-12-21: "a random intro is ideal"): the intros play in battle
	// phase 0 (P1's) and 1 (P2's); a moveset put on as phase 0 begins plays its own intro (2026-12-20 versus log: the leftover Practice pick
	// went on at 21 -> 0 and Akuma's intro played). So the match's pick is made as phase 0 (or 1, when a fight skips 0) begins.
	// (only while a Mokujin fighter has its moveset, as before M1b - loading frames do not count)
	bool any_ready = false;
	for (int s = 0; s < 2; ++s)
	{
		uint64_t m = 0;
		any_ready |= a[s] && t7::rd(boss::fighter_at(s) + 0x1520, m) && m;
	}
	bool round_pick = false;
	const int last = g_last_ph;
	if (!any_ready)
		;
	else if ((ph == 0 || ph == 1) && last != 0 && last != 1)
		round_pick = true, g_round1 = true; // a match's intro
	else if (ph == 3 && last != 3)
	{
		if (!g_round1)
			round_pick = true; // a later round's call
		g_round1 = false;
	}
	const bool now = g_next.exchange(false);
	bool ready[2] = {};
	for (int s = 0; s < 2; ++s)
		side_tick(s, a[s], ph, round_pick && !(g_early[s] && (ph == 3 || ph == 0 || ph == 1)), now, ready[s]); // made already in phase_pre (round / rematch)
	if (ph != 5 && ph != 6) // (6 = the short next-round phase, should a frame ever see it; a frame seeing 4 there would clear it - see the log)
		g_early[0] = g_early[1] = false;
	if (!ready[0] && !ready[1])
	{
		g_last_ph = -1; // no Mokujin fight (loading / menus): the next one starts over
		if ((a[0] || a[1]) && g_sets.size() > 8)
			logf("moku: no fight - %zu read movesets freed", g_sets.size()), g_cur[0] = g_cur[1] = nullptr, g_sets.clear();
	}
	else
		g_last_ph = ph;
}

} // namespace moku
