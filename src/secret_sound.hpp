// v2.0 W6 6b sounds step (approved 2026-12-06): the boss's own sound effects.
// Her moves' sound properties are gone in the converted moveset (and their cue numbers belong to another sound system),
// so the mod plays them itself: t7ghost\machine\bse.dat (tools/w6b/mksound.py: 24 mono PCM16 sounds + 749 events
// "move, frame -> sound") through a small XAudio2 mixer of its own (xaudio2_9.dll loaded at run time, no new import).
// Author's answers: an interrupted move's sounds ring out; the old game's shared hit / guard / landing cues are left
// out (T7's own hit sounds play); centred, no panning; the volume follows the game's settings.
// Volume: the game drives Wwise with the game parameters "Master_Volume" and "SE_Voice_Volume" (strings in the exe);
// SetRTPCValue is hooked (the three exported overloads) and the last value of each is kept. What range they use is
// logged with the first calls: 0-10.
// Both builds since W6 Build 1 (2026-12-06): driven by secret_boss.hpp (the real fight and the dev bench).
#pragma once
#include <xaudio2.h>
namespace bsnd
{
struct Snd
{
	uint32_t rate = 0;
	std::vector<int16_t> pcm;
};
struct Ev
{
	uint16_t frame, snd;
};
std::vector<Snd> g_snd;
std::vector<std::vector<Ev>> g_ev; // by move id
IXAudio2 *g_xa = nullptr;
IXAudio2MasteringVoice *g_master = nullptr;
std::vector<IXAudio2SourceVoice *> g_live;
std::atomic<float> g_rtpc_master{ -1.0f }, g_rtpc_se{ -1.0f };
std::atomic<bool> g_cut{ false }; // the boss fight's result cut: what plays stops, nothing new until her next fight
// our own level in percent, on top of the game's settings. 15 = the author's match with the game's own sounds
// (2026-12-06; 100 was much too loud). The F1 slider stays for debugging / later adjustment (author's wish).
constexpr int kGain = 15; // % (author-tested)
int g_state = 0;               // 0 not tried, 1 ready, -1 failed
int g_started = 0;

// first test (2026-12-06): the game's two values run 0-10 (its option steps; master 10, effects 8 on the author's
// machine) - read as percent they gave a level of 0.008, and 1 counted as full
float scale(float v) { return v < 0 ? 1.0f : std::clamp(v / 10.0f, 0.0f, 1.0f); }
float volume() { return scale(g_rtpc_master) * scale(g_rtpc_se) * float(kGain) / 100.0f; }

// ---- the game's volume settings, as it hands them to Wwise
using RtpcW = int(__fastcall *)(const wchar_t *, float, uint64_t, int32_t, int, bool);
using RtpcA = int(__fastcall *)(const char *, float, uint64_t, int32_t, int, bool);
using RtpcId = int(__fastcall *)(uint32_t, float, uint64_t, int32_t, int, bool);
RtpcW g_rtpc_w = nullptr;
RtpcA g_rtpc_a = nullptr;
RtpcId g_rtpc_id = nullptr;
std::atomic<int> g_rtpc_logged{ 0 };
void note(int which, float v, uint64_t go, const char *how)
{
	(which == 0 ? g_rtpc_master : g_rtpc_se).store(v);
	if (g_rtpc_logged.fetch_add(1) < 40)
		logf("secret snd: the game sets %s = %.3f (%s, object %llX)", which == 0 ? "Master_Volume" : "SE_Voice_Volume", v, how, (unsigned long long)go);
}
int __fastcall rtpc_w_hook(const wchar_t *name, float v, uint64_t go, int32_t t, int curve, bool b)
{
	if (name && _wcsicmp(name, L"Master_Volume") == 0)
		note(0, v, go, "by name");
	else if (name && _wcsicmp(name, L"SE_Voice_Volume") == 0)
		note(1, v, go, "by name");
	return g_rtpc_w(name, v, go, t, curve, b);
}
int __fastcall rtpc_a_hook(const char *name, float v, uint64_t go, int32_t t, int curve, bool b)
{
	if (name && _stricmp(name, "Master_Volume") == 0)
		note(0, v, go, "by narrow name");
	else if (name && _stricmp(name, "SE_Voice_Volume") == 0)
		note(1, v, go, "by narrow name");
	return g_rtpc_a(name, v, go, t, curve, b);
}
int __fastcall rtpc_id_hook(uint32_t id, float v, uint64_t go, int32_t t, int curve, bool b)
{
	if (id == 0xF920AF90u) // FNV-1 of "master_volume"
		note(0, v, go, "by id");
	else if (id == 0xB3FC181Fu) // "se_voice_volume"
		note(1, v, go, "by id");
	return g_rtpc_id(id, v, go, t, curve, b);
}
void install()
{
	const HMODULE exe = GetModuleHandleW(nullptr);
	struct
	{
		const char *sym;
		void *hook;
		void **orig;
	} h[] = { { "?SetRTPCValue@SoundEngine@AK@@YA?AW4AKRESULT@@PEB_WM_KJW4AkCurveInterpolation@@_N@Z", &rtpc_w_hook, reinterpret_cast<void **>(&g_rtpc_w) },
		{ "?SetRTPCValue@SoundEngine@AK@@YA?AW4AKRESULT@@PEBDM_KJW4AkCurveInterpolation@@_N@Z", &rtpc_a_hook, reinterpret_cast<void **>(&g_rtpc_a) },
		{ "?SetRTPCValue@SoundEngine@AK@@YA?AW4AKRESULT@@KM_KJW4AkCurveInterpolation@@_N@Z", &rtpc_id_hook, reinterpret_cast<void **>(&g_rtpc_id) } };
	int ok = 0;
	for (auto &e : h)
		if (void *f = reinterpret_cast<void *>(GetProcAddress(exe, e.sym)))
			ok += MH_CreateHook(f, e.hook, e.orig) == MH_OK && MH_EnableHook(f) == MH_OK;
	logf("secret snd: %d of 3 volume hooks", ok);
}

// ---- the mixer
bool init(const std::wstring &dir)
{
	if (g_state)
		return g_state > 0;
	g_state = -1;
	FILE *f = _wfopen((dir + L"machine\\bse.dat").c_str(), L"rb");
	if (!f)
		return logf("secret snd: machine\\bse.dat not found - no sounds"), false;
	uint32_t head[3] = {};
	bool ok = fread(head, 4, 3, f) == 3 && memcmp(head, "BSE1", 4) == 0 && head[1] <= 64 && head[2] <= 20000;
	std::vector<uint32_t> info(ok ? head[1] * 2 : 0);
	ok = ok && fread(info.data(), 4, info.size(), f) == info.size();
	if (ok)
	{
		g_snd.resize(head[1]);
		for (uint32_t i = 0; ok && i < head[1]; ++i)
		{
			g_snd[i].rate = info[i * 2];
			ok = info[i * 2 + 1] < 48000u * 30;
			if (ok)
				g_snd[i].pcm.resize(info[i * 2 + 1]), ok = fread(g_snd[i].pcm.data(), 2, g_snd[i].pcm.size(), f) == g_snd[i].pcm.size();
		}
		for (uint32_t i = 0; ok && i < head[2]; ++i)
		{
			uint16_t e[4];
			ok = fread(e, 2, 4, f) == 4;
			if (ok && e[0] < 4096 && e[2] < g_snd.size())
			{
				if (g_ev.size() <= e[0])
					g_ev.resize(size_t(e[0]) + 1);
				g_ev[e[0]].push_back({ e[1], e[2] });
			}
		}
	}
	fclose(f);
	if (!ok)
		return logf("secret snd: machine\\bse.dat is damaged - no sounds"), false;
	const HMODULE dll = LoadLibraryW(L"XAudio2_9.dll");
	using Create = HRESULT(__stdcall *)(IXAudio2 **, UINT32, XAUDIO2_PROCESSOR);
	const Create create = dll ? reinterpret_cast<Create>(GetProcAddress(dll, "XAudio2Create")) : nullptr;
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	HRESULT hr = create ? create(&g_xa, 0, XAUDIO2_DEFAULT_PROCESSOR) : E_NOINTERFACE;
	if (SUCCEEDED(hr))
		hr = g_xa->CreateMasteringVoice(&g_master);
	if (FAILED(hr))
		return logf("secret snd: XAudio2 not available (%08lX) - no sounds", (unsigned long)hr), false;
	g_state = 1;
	logf("secret snd: %zu sounds, events for %zu move ids; the game's volumes so far: master %.3f, effects %.3f (-1 = not set yet)", g_snd.size(), g_ev.size(),
		g_rtpc_master.load(), g_rtpc_se.load());
	return true;
}
void sweep()
{
	for (size_t i = 0; i < g_live.size();)
	{
		XAUDIO2_VOICE_STATE st{};
		g_live[i]->GetState(&st, XAUDIO2_VOICE_NOSAMPLESPLAYED);
		if (st.BuffersQueued == 0)
			g_live[i]->DestroyVoice(), g_live.erase(g_live.begin() + i);
		else
			++i;
	}
}
void stop_all()
{
	for (auto *v : g_live)
		v->Stop(), v->DestroyVoice();
	g_live.clear();
}
void cut()
{
	g_cut = true;
	if (g_state == 1)
		stop_all();
}
void play(int n)
{
	if (g_state != 1 || n < 0 || size_t(n) >= g_snd.size() || g_snd[n].pcm.empty())
		return;
	if (g_live.size() >= 48) // far more than her busiest move overlaps; the oldest goes
		g_live.front()->Stop(), g_live.front()->DestroyVoice(), g_live.erase(g_live.begin());
	WAVEFORMATEX wf{};
	wf.wFormatTag = WAVE_FORMAT_PCM, wf.nChannels = 1, wf.nSamplesPerSec = g_snd[n].rate, wf.wBitsPerSample = 16;
	wf.nBlockAlign = 2, wf.nAvgBytesPerSec = wf.nSamplesPerSec * 2;
	IXAudio2SourceVoice *v = nullptr;
	if (FAILED(g_xa->CreateSourceVoice(&v, &wf)))
		return;
	XAUDIO2_BUFFER b{};
	b.Flags = XAUDIO2_END_OF_STREAM, b.AudioBytes = UINT32(g_snd[n].pcm.size() * 2), b.pAudioData = reinterpret_cast<const BYTE *>(g_snd[n].pcm.data());
	if (FAILED(v->SubmitSourceBuffer(&b)) || FAILED(v->Start()))
		return v->DestroyVoice();
	g_live.push_back(v), ++g_started;
}
// every game frame: `move` = her current move in OUR file (-1 = she is not there), `frame` = its timer (1 = first frame)
void tick(const std::wstring &dir, int move, int frame)
{
	static int last_move = -1, last_frame = 0;
	static float last_vol = -1;
	if (move < 0 && g_state == 0)
		return;
	if (!init(dir))
		return;
	sweep();
	const float vol = volume();
	if (vol != last_vol)
		g_master->SetVolume(vol), logf("secret snd: level %.2f (master %.3f, effects %.3f, own %d %%)", vol, g_rtpc_master.load(), g_rtpc_se.load(), kGain),
			last_vol = vol;
	if (move < 0 || g_cut)
		return void(last_move = -1);
	// a new move, or the same move started again (a loop): from its first frame
	const int from = move != last_move || frame < last_frame ? 0 : last_frame;
	if (size_t(move) < g_ev.size() && frame - from <= 30) // a jump of the timer (99999 = a forced move's end) plays nothing
		for (const Ev &e : g_ev[move])
			if (e.frame > from && e.frame <= frame)
				play(e.snd);
	last_move = move, last_frame = frame;
}
} // namespace bsnd
