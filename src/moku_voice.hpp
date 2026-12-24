// v2.0 W7 Mokujin's VOICE (2026-12-23, the author): he speaks only in his intros and win poses - one of his five lines (MOKUJIN 1-5.wav, at random,
// never the same twice in a row) in place of the line of the character whose intro / win pose he mimics, starting when that character's speech starts;
// a skipped intro cuts his line short. Never the mimicked character's own line (it would play when the opponent is that character: its bank is loaded).
// The author's rule: every mimicked intro / win pose counts as speaking (growls, kiais, machine sounds included). Facts (the research notes 15.26):
//  - an intro / win line = 0x2DC340(sound interface, fighter, event name = the move's name, e.g. "jl_s00"), posted at once (skins.hpp voice_named_hook);
//  - when the speech starts: the character's subtitle record for that move (Binary/subtitles/<CODE>/us/<CODE>_sub.bin, start frame / 60) for 245 of the
//    380 poses; the others (no words: growls, kiais, laughs) = the loudest part of the original line (offline, tools: build/tmp poses / est scripts);
//    a pose not in the table: 1 s;
//  - his bank: skins.hpp (AkBankVoiceJIN_MOK, events jin_mok_jz_s00 [_2 .. _5]); the post call names his event while skapi::t_moku_line is set;
//  - the Start skip of an intro: 0x6E7950(fighter 1, fighter 2) returns true (callers in the phase 0 / 1 handlers 0x6DF344 / 0x6DF548);
//  - a line is stopped by its playing id: AK::SoundEngine::StopPlayingID (exported by name).
#pragma once
namespace moku::voice {
struct Pose { const char *ev; int ms; };
constexpr Pose kPoses[] = { // sorted by name: the mimicked pose's event -> ms from its start to the speech
	{ "aa_s00", 80 }, { "aa_s01", 2000 }, { "aa_s02", 600 }, { "aa_s03", 2030 }, { "aa_w00", 70 }, { "aa_w01", 20 },
	{ "aa_w02", 20 }, { "ab_s00", 170 }, { "ab_s01", 1230 }, { "ab_s02", 570 }, { "ab_w00", 250 }, { "ab_w01", 430 },
	{ "ab_w02", 100 }, { "ak_s01", 4167 }, { "ak_s03", 2000 }, { "an_s00", 770 }, { "an_s01", 2100 }, { "an_s02", 1400 },
	{ "an_s03", 500 }, { "an_s04", 6000 }, { "an_w00", 2370 }, { "an_w01", 1500 }, { "an_w02", 30 }, { "as_s00", 3080 },
	{ "as_s01", 1220 }, { "as_s02", 980 }, { "as_s03", 80 }, { "as_s04", 1000 }, { "as_w00", 250 }, { "as_w01", 830 },
	{ "as_w02", 1820 }, { "b7_s00", 320 }, { "b7_s01", 2260 }, { "b7_s02", 1780 }, { "b7_s03", 140 }, { "b7_s04", 1220 },
	{ "b7_s05", 1800 }, { "b7_w00", 1400 }, { "b7_w01", 2160 }, { "b7_w02", 1760 }, { "bo_s00", 2780 }, { "bo_s01", 340 },
	{ "bo_s02", 2040 }, { "bo_s03", 2240 }, { "bo_s04", 400 }, { "bo_w00", 1370 }, { "bo_w01", 400 }, { "bx_s00", 80 },
	{ "bx_s01", 1230 }, { "bx_s02", 1760 }, { "bx_s03", 3840 }, { "bx_w00", 1500 }, { "bx_w01", 5420 }, { "cp_s00", 2670 },
	{ "cp_s01", 1570 }, { "cp_s02", 3520 }, { "cp_s03", 330 }, { "cp_w00", 1080 }, { "cp_w01", 240 }, { "cp_w02", 1670 },
	{ "cs_s00", 920 }, { "cs_s01", 2800 }, { "cs_s02", 2860 }, { "cs_s03", 1120 }, { "cs_w00", 280 }, { "cs_w01", 220 },
	{ "cs_w02", 200 }, { "cz_s00", 1600 }, { "cz_s01", 720 }, { "cz_s02", 40 }, { "cz_w00", 2060 }, { "cz_w01", 80 },
	{ "cz_w02", 2480 }, { "dc_s00", 480 }, { "dc_s01", 550 }, { "dc_s02", 400 }, { "dc_w00", 480 }, { "dc_w01", 4020 },
	{ "dc_w02", 120 }, { "dj_s00", 330 }, { "dj_s01", 700 }, { "dj_s02", 3580 }, { "dj_w00", 1280 }, { "dj_w01", 360 },
	{ "dj_w02", 1140 }, { "dj_w03", 3040 }, { "fa_s00", 1700 }, { "fa_s02", 0 }, { "fa_s03", 267 }, { "fa_w00", 0 },
	{ "fa_w02", 217 }, { "fr_s00", 3120 }, { "fr_s01", 1240 }, { "fr_s02", 130 }, { "fr_s03", 250 }, { "fr_w00", 1720 },
	{ "fr_w01", 2300 }, { "fr_w02", 2100 }, { "fu_s00", 860 }, { "fu_s01", 730 }, { "fu_s02", 1450 }, { "fu_s03", 1470 },
	{ "fu_s04", 1220 }, { "fu_w00", 120 }, { "fu_w01", 1180 }, { "fu_w02", 1400 }, { "he_s00", 2600 }, { "he_s01", 600 },
	{ "he_s02", 700 }, { "he_s03", 270 }, { "he_s04", 70 }, { "he_s05", 980 }, { "he_s06", 30 }, { "he_w00", 1160 },
	{ "he_w01", 1650 }, { "he_w02", 230 }, { "he_w03", 300 }, { "hw_s00", 30 }, { "hw_s01", 1830 }, { "hw_s02", 360 },
	{ "hw_s03", 0 }, { "hw_s04", 2250 }, { "hw_w00", 50 }, { "hw_w01", 180 }, { "hw_w02", 0 }, { "it_s00", 670 },
	{ "it_s01", 1400 }, { "it_s02", 2730 }, { "it_s03", 0 }, { "it_w00", 1670 }, { "it_w01", 1750 }, { "it_w02", 680 },
	{ "jc_s00", 1680 }, { "jc_s01", 1260 }, { "jc_s02", 1140 }, { "jc_w00", 3500 }, { "jc_w01", 60 }, { "jc_w02", 2560 },
	{ "jl_s00", 2100 }, { "jl_s01", 680 }, { "jl_s02", 2830 }, { "jl_s03", 5200 }, { "jl_w00", 3020 }, { "jl_w01", 880 },
	{ "jl_w02", 4480 }, { "jz_s00", 2430 }, { "jz_s01", 1670 }, { "jz_s02", 1080 }, { "jz_s03", 120 }, { "jz_s04", 1350 },
	{ "jz_w00", 300 }, { "jz_w01", 1730 }, { "jz_w02", 1580 }, { "ka_s00", 230 }, { "ka_s01", 1880 }, { "ka_s02", 470 },
	{ "ka_s03", 100 }, { "ka_s04", 1100 }, { "ka_s05", 250 }, { "ka_s06", 470 }, { "ka_s07", 1700 }, { "ka_w00", 1120 },
	{ "ka_w01", 2080 }, { "ka_w02", 1720 }, { "kg_s00", 240 }, { "kg_s01", 1480 }, { "kg_s02", 940 }, { "kg_s03", 2300 },
	{ "kg_w00", 1580 }, { "kg_w01", 2360 }, { "km_s00", 20 }, { "km_s01", 280 }, { "km_s02", 3820 }, { "km_w00", 960 },
	{ "km_w01", 1780 }, { "km_w02", 2360 }, { "km_w03", 2080 }, { "kt_s00", 500 }, { "kt_s01", 20 }, { "kt_s02", 2950 },
	{ "kt_s03", 3270 }, { "kt_s04", 2520 }, { "kt_s05", 3250 }, { "kt_w00", 5100 }, { "kt_w01", 3880 }, { "kt_w02", 1580 },
	{ "kt_w03", 3720 }, { "kz_s00", 1250 }, { "kz_s01", 40 }, { "kz_s02", 1030 }, { "kz_s03", 1640 }, { "kz_s04", 370 },
	{ "kz_s05", 30 }, { "kz_s06", 2370 }, { "kz_w00", 800 }, { "kz_w01", 1180 }, { "kz_w02", 860 }, { "la_s00", 30 },
	{ "la_s01", 2400 }, { "la_s02", 670 }, { "la_s03", 600 }, { "la_s04", 20 }, { "la_w00", 830 }, { "la_w01", 870 },
	{ "la_w02", 3150 }, { "le_s00", 0 }, { "le_s01", 1670 }, { "le_s02", 1200 }, { "le_w00", 1770 }, { "le_w01", 0 },
	{ "le_w02", 3220 }, { "ln_s00", 2000 }, { "ln_s01", 420 }, { "ln_s02", 1000 }, { "ln_s03", 2460 }, { "ln_s04", 2220 },
	{ "ln_w00", 2430 }, { "ln_w01", 20 }, { "ln_w02", 1580 }, { "lw_s00", 1080 }, { "lw_s01", 1680 }, { "lw_s02", 1370 },
	{ "lw_s03", 2320 }, { "lw_w00", 1960 }, { "lw_w01", 820 }, { "ma_s00", 670 }, { "ma_s01", 300 }, { "ma_s02", 1140 },
	{ "ma_s03", 0 }, { "ma_w00", 1830 }, { "ma_w01", 170 }, { "ma_w02", 670 }, { "mn_s00", 1270 }, { "mn_s01", 2670 },
	{ "mn_s02", 800 }, { "mn_s03", 2800 }, { "mn_s04", 1680 }, { "mn_w00", 380 }, { "mn_w01", 20 }, { "mn_w02", 130 },
	{ "mn_w03", 620 }, { "mu_s00", 4270 }, { "mu_s01", 2170 }, { "mu_s02", 30 }, { "mu_s03", 170 }, { "mu_w00", 1670 },
	{ "mu_w01", 2530 }, { "mu_w02", 30 }, { "mu_w04", 3380 }, { "mx_s00", 1530 }, { "mx_s01", 330 }, { "mx_s02", 1820 },
	{ "mx_s03", 1550 }, { "mx_s04", 120 }, { "mx_s05", 1580 }, { "mx_w00", 2580 }, { "mx_w01", 20 }, { "mx_w02", 0 },
	{ "my_s00", 1400 }, { "my_s01", 167 }, { "my_s03", 1400 }, { "my_s04", 1400 }, { "my_s05", 1400 }, { "my_s06", 5833 },
	{ "my_w00", 1433 }, { "my_w01", 2233 }, { "my_w02", 2417 }, { "mz_s00", 1967 }, { "mz_s01", 2200 }, { "mz_s02", 1583 },
	{ "mz_s03", 1167 }, { "mz_s04", 1383 }, { "mz_w00", 167 }, { "mz_w01", 1500 }, { "mz_w02", 583 }, { "mz_w03", 500 },
	{ "mz_w04", 333 }, { "mz_w05", 2500 }, { "na_s00", 9170 }, { "na_s01", 5700 }, { "na_s02", 5170 }, { "na_s03", 3330 },
	{ "na_w00", 2930 }, { "na_w01", 20 }, { "na_w02", 1700 }, { "na_w03", 1700 }, { "nb_s00", 4500 }, { "nb_s03", 3167 },
	{ "nb_w00", 5050 }, { "nb_w01", 3550 }, { "nc_s00", 3170 }, { "nc_s01", 1320 }, { "nc_s02", 500 }, { "nc_s03", 900 },
	{ "nc_w00", 2840 }, { "nc_w01", 3770 }, { "nc_w02", 2820 }, { "nd_s00", 4340 }, { "nd_s01", 1230 }, { "nd_s02", 5700 },
	{ "nd_w00", 0 }, { "nd_w01", 2970 }, { "nd_w02", 3630 }, { "ni_s00", 2080 }, { "ni_s01", 2220 }, { "ni_s02", 400 },
	{ "ni_s03", 1000 }, { "ni_w00", 3130 }, { "ni_w01", 3600 }, { "ni_w02", 1880 }, { "pl_s00", 1670 }, { "pl_s01", 2040 },
	{ "pl_s02", 1420 }, { "pl_s03", 3300 }, { "pl_w00", 2180 }, { "pl_w01", 760 }, { "pl_w02", 2620 }, { "pn_s00", 80 },
	{ "pn_s01", 480 }, { "pn_s02", 2300 }, { "pn_w00", 960 }, { "pn_w01", 3080 }, { "pn_w02", 2080 }, { "qt_s00", 2900 },
	{ "qt_s01", 4500 }, { "qt_s02", 5350 }, { "qt_s03", 6470 }, { "qt_s04", 5000 }, { "qt_w00", 4000 }, { "qt_w01", 800 },
	{ "qt_w02", 8000 }, { "re_s00", 3050 }, { "re_s01", 2940 }, { "re_s02", 5000 }, { "re_s03", 6480 }, { "re_w00", 540 },
	{ "re_w01", 3000 }, { "re_w02", 2800 }, { "sm_s00", 2600 }, { "sm_s01", 4350 }, { "sm_s02", 4480 }, { "sm_s03", 2600 },
	{ "sm_w00", 3880 }, { "sm_w01", 5700 }, { "sm_w02", 420 }, { "ta_s00", 1050 }, { "ta_s01", 380 }, { "ta_s02", 2840 },
	{ "ta_s03", 460 }, { "ta_w00", 3360 }, { "ta_w01", 4720 }, { "un_s00", 720 }, { "un_s01", 80 }, { "un_s02", 1500 },
	{ "un_s03", 3240 }, { "un_s04", 170 }, { "un_w00", 1230 }, { "un_w01", 70 }, { "un_w02", 2160 }, { "va_s00", 1580 },
	{ "va_s01", 180 }, { "va_s02", 2420 }, { "va_s03", 1080 }, { "va_w00", 560 }, { "va_w01", 20 }, { "va_w02", 5280 },
	{ "vp_s00", 400 }, { "vp_s01", 40 }, { "vp_s02", 3680 }, { "vp_s03", 800 }, { "vp_s04", 330 }, { "vp_w00", 1220 },
	{ "vp_w01", 4880 }, { "vp_w02", 1500 }, { "ym_s00", 3020 }, { "ym_s01", 100 }, { "ym_s02", 1040 }, { "ym_s03", 1500 },
	{ "ym_w00", 1200 }, { "ym_w01", 1480 },
};
constexpr int kLines = 5, kDefaultMs = 1000, kLineMs = 3200; // his lines are 1.7 - 2.7 s
constexpr uintptr_t kSkip = 0x6E7950;
using SkipFn = bool(__fastcall *)(uintptr_t, uintptr_t);
SkipFn g_skip_orig = nullptr;
struct Pending { uintptr_t self = 0, f = 0; ULONGLONG due = 0; int line = 0, phase = -1, ms = 0; char ev[16] = {}; };
std::mutex g_mx;
Pending g_pend[2];
uint32_t g_playing[2] = {};
ULONGLONG g_until[2] = {};
int g_last = 0;

int pose_ms(const char *ev) // -1 = not an intro / win pose name ("xx_s00" / "xx_w00")
{
	char low[16] = {};
	size_t n = 0;
	for (; ev[n] && n < sizeof low - 1; ++n)
		low[n] = char(tolower(uint8_t(ev[n])));
	if (n != 6 || low[2] != '_' || (low[3] != 's' && low[3] != 'w') || !isdigit(uint8_t(low[4])) || !isdigit(uint8_t(low[5])) || !isalnum(uint8_t(low[0])) ||
		!isalnum(uint8_t(low[1])))
		return -1;
	const Pose *e = std::end(kPoses);
	const Pose *it = std::lower_bound(std::begin(kPoses), e, low, [](const Pose &p, const char *k) { return strcmp(p.ev, k) < 0; });
	return it != e && strcmp(it->ev, low) == 0 ? it->ms : kDefaultMs;
}
int side_of(uintptr_t f)
{
	int32_t s = -1;
	return f && t7::rd(f + 0x14D8, s) && (s == 0 || s == 1) ? s : -1;
}
bool fighter_is_moku(uintptr_t f)
{
	const int s = side_of(f);
	return s >= 0 && g_act[s].load() && !sel::online_now();
}
// skins.hpp voice_named_hook: a named line of a Mokujin fighter - his own line later (pose), nothing now
bool on_named(uintptr_t self, uintptr_t f, const char *ev)
{
	if (!fighter_is_moku(f))
		return false;
	const int s = side_of(f), ms = pose_ms(ev);
	if (ms < 0)
		return MK_DLOG("moku voice: P%d's line %s left out (not an intro / win pose)", s + 1, ev), true;
	if (skins::g_moku_bank.load() != 2)
		return logf("moku voice: P%d's pose %s - his voice bank is not loaded, silent", s + 1, ev), true;
	static std::minstd_rand rng(std::random_device{}()); // our own: the game's random numbers stay as they are
	int line = 1 + int(rng() >> 8) % (kLines - 1);
	if (line >= g_last)
		++line; // never the last one again
	std::lock_guard lk(g_mx);
	g_last = line;
	Pending &p = g_pend[s];
	p.self = self, p.f = f, p.due = GetTickCount64() + ULONGLONG(ms), p.line = line, p.phase = boss::phase(), p.ms = ms;
	strncpy_s(p.ev, ev, _TRUNCATE);
	return true;
}
void stop(int s, const char *why)
{
	using StopFn = void(__cdecl *)(uint32_t, int32_t, int32_t);
	static const StopFn fn = reinterpret_cast<StopFn>(GetProcAddress(GetModuleHandleW(nullptr), "?StopPlayingID@SoundEngine@AK@@YAXKJW4AkCurveInterpolation@@@Z"));
	if (g_playing[s] && GetTickCount64() < g_until[s])
	{
		if (fn)
			fn(g_playing[s], 0, 4); // at once (linear)
		logf("moku voice: P%d's line stopped (%s)%s", s + 1, why, fn ? "" : " - Wwise stop not found");
	}
	g_playing[s] = 0;
}
bool __fastcall skip_hook(uintptr_t f1, uintptr_t f2) // the Start skip of an intro (phase 0 / 1)
{
	const bool r = g_skip_orig(f1, f2);
	if (r)
	{
		std::lock_guard lk(g_mx);
		for (int s = 0; s < 2; ++s)
		{
			if (g_pend[s].line)
				MK_DLOG("moku voice: P%d's line for %s dropped (intro skipped)", s + 1, g_pend[s].ev), g_pend[s] = {};
			stop(s, "intro skipped");
		}
	}
	return r;
}
void tick() // game thread, every frame
{
	std::lock_guard lk(g_mx);
	const ULONGLONG now = GetTickCount64();
	const int ph = boss::phase();
	for (int s = 0; s < 2; ++s)
	{
		Pending &p = g_pend[s];
		if (!p.line)
			continue;
		if (ph != p.phase || !g_act[s].load())
		{
			MK_DLOG("moku voice: P%d's line for %s dropped (the phase went %d -> %d before its time)", s + 1, p.ev, p.phase, ph);
			p = {};
			continue;
		}
		if (now < p.due)
			continue;
		skapi::t_moku_line = p.line, skapi::t_posted = 0;
		skins::g_vnamed_orig(p.self, p.f, "jz_s00"); // named his event at the post (skins.hpp voice_name)
		skapi::t_moku_line = 0;
		g_playing[s] = skapi::t_posted, g_until[s] = now + kLineMs;
		logf("moku voice: P%d says MOKUJIN %d (mimicked pose %s, %d ms after its start)%s", s + 1, p.line, p.ev, p.ms, g_playing[s] ? "" : " - NOT played");
		p = {};
	}
}
int cell_no() { return sel::g_cell; }
void install()
{
	void *at = reinterpret_cast<void *>(t7::exe_base() + kSkip);
	static const uint8_t pro[] = { 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B };
	const bool sk = coex::cmp(at, pro, sizeof pro) == 0 && MH_CreateHook(at, reinterpret_cast<void *>(&skip_hook), reinterpret_cast<void **>(&g_skip_orig)) == MH_OK &&
		MH_EnableHook(at) == MH_OK;
	skapi::g_moku_voice = &on_named, skapi::g_moku_fighter = &fighter_is_moku, skapi::g_moku_cell_no = &cell_no;
	logf("moku voice: ready (%zu poses timed; intro skip %s)", std::size(kPoses), sk ? "watched" : "NOT watched - a skipped intro does not cut his line");
}
} // namespace moku::voice
