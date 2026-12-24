// v2.0 W6 6c step 2 (2026-12-06): the secret boss fight's red-lit Mishima Building.
//
// The look is a changed copy of ONE level file (Maps/stg08_light.umap: lights, sky light, fog, post process, the
// character rim), in a small pak that answers only from the challenge's "Yes" until the boss fight is over - every other
// Mishima Building fight and online play get the game's own file. Level files are looked up again for every fight
// (the research notes 9.1), so the switch is per fight.
//
// No game file ships: the accepted look (variant "AC", author 2026-12-06) is a CHANGE LIST (secret_stage_delta.inc, made
// by tools/w6c/build_red.py + mkdelta.py: copy ranges of the player's own file + ~1.8 KB of our bytes). At the first
// "Yes" of a session a thread reads the player's stg08_light.umap from the game's paks, checks it is the expected file
// (SHA-1), applies the list, checks the result and writes t7ghost\machine\machine_stage.pak; the game thread mounts it.
// If anything fails - or another mod replaces Mishima Building (a ~Mods pak or a Custom Stage Framework "Replace" with
// stg08 level files; the author's answer 4) - the fight keeps the game's own lighting; the held transition
// (ghostbattle.hpp next_round_hook) does not depend on any of this.
#pragma once

namespace secret {

namespace stagelook {
const uint8_t kDelta[] = {
#include "secret_stage_delta.inc"
};

// the change list applied to the player's own file; false = not the expected file / a damaged list
bool apply_changes(const std::vector<uint8_t> &src, std::vector<uint8_t> &dst)
{
	const uint8_t *p = kDelta, *end = kDelta + sizeof kDelta;
	uint8_t sha[20];
	if (sizeof kDelta < 48 || memcmp(p, "SL1", 4) != 0 || !csf::sha1(src.data(), src.size(), sha) || memcmp(sha, p + 4, 20) != 0)
		return false;
	uint32_t size = 0;
	memcpy(&size, p + 44, 4);
	dst.clear(), dst.reserve(size);
	for (p += 48; p < end;)
	{
		const uint8_t op = *p++;
		uint32_t a = 0, n = 0;
		if (op == 0 && end - p >= 8)
		{
			memcpy(&a, p, 4), memcpy(&n, p + 4, 4), p += 8;
			if (uint64_t(a) + n > src.size())
				return false;
			dst.insert(dst.end(), src.begin() + a, src.begin() + a + n);
		}
		else if (op == 1 && end - p >= 4)
		{
			memcpy(&n, p, 4), p += 4;
			if (n > size_t(end - p))
				return false;
			dst.insert(dst.end(), p, p + n), p += n;
		}
		else
			return false;
	}
	return dst.size() == size && csf::sha1(dst.data(), dst.size(), sha) && memcmp(sha, kDelta + 24, 20) == 0;
}

enum { kIdle, kWorking, kReady, kFailed };
std::atomic<int> g_state{ kIdle };
std::wstring g_pak; // written by the thread before kReady

// another mod's Mishima Building (level files stg08 / stg08a / stg08_switch): a ~Mods pak, or a Replace stage mod
std::string other_mod()
{
	std::lock_guard lk(csf::g_mx);
	for (const std::string &lv : csf::g_tilde_levels)
		if (lv.rfind("stg08", 0) == 0)
			return "a ~Mods pak replaces " + lv;
	for (const csf::Mod &m : csf::g_mods)
		if (m.choice == csf::kReplace && m.level.rfind("stg08", 0) == 0)
			return "a stage mod replaces " + m.level;
	return "";
}

void prepare()
{
	int idle = kIdle;
	if (!g_state.compare_exchange_strong(idle, kWorking))
		return;
	std::thread([] {
		const ULONGLONG t0 = GetTickCount64();
		const char *err = nullptr;
		const std::string other = other_mod();
		std::vector<uint8_t> src, dst;
		if (csf::g_scan_count.load() == 0)
			err = "the stage scan has not finished";
		else if (!other.empty())
			err = other.c_str();
		else
		{
			const std::wstring paks = csf::win64_dir() + L"..\\..\\Content\\Paks\\";
			std::map<std::string, csf::PakFile> ix;
			csf::index_paks({ paks + L"pakchunk1-WindowsNoEditor.pak", paks + L"pakchunk1-WindowsNoEditor_P.pak" }, { "maps/stg08_light.umap" }, ix);
			const std::wstring path = g_dir + L"machine\\machine_stage.pak";
			if (ix.empty() || !csf::read_pak_file(ix.begin()->second, src))
				err = "the game's lighting file was not found in its paks";
			else if (!apply_changes(src, dst))
				err = "the game's lighting file is not the expected one";
			else
			{
				std::vector<std::pair<std::string, std::vector<uint8_t>>> files;
				files.emplace_back("TekkenGame/Content/Maps/stg08_light.umap", dst);
				if (!csf::write_pak(path, files))
					err = "the look's file could not be written";
				else
					g_pak = path;
			}
		}
		if (err)
			logf("secret: stage look - %s: the game's own lighting stays", err);
		else
			logf("secret: stage look made from the game's own file (%zu -> %zu bytes, %llu ms)", src.size(), dst.size(), GetTickCount64() - t0);
		g_state = err ? kFailed : kReady;
	}).detach();
}
} // namespace stagelook

// the accepted look (6c), made at run time from the game's own lighting file
constexpr int kLooks = 1;
constexpr uint32_t kLookOrder = 1400; // above ~Mods (103), add-on paks (200+), stage mods (1000 / 1100), name pictures (1300+)
int g_look_live[kLooks + 1] = { -1, -1 };
bool g_look_tried[kLooks + 1] = {};

void model_tick(); // below: her model (6b step 4 M3)

// game thread, once a frame (mode_secret.hpp frame)
void stage_tick()
{
	constexpr int look = 1;
	const bool want = g_stage_want && !csf::online_now();
	if (want && g_look_live[look] < 0 && !g_look_tried[look])
	{
		std::wstring path;
		stagelook::prepare();
		const int st = stagelook::g_state;
		if (st == stagelook::kReady)
			path = stagelook::g_pak;
		else if (st == stagelook::kFailed)
			g_look_tried[look] = true;
		if (!path.empty())
		{
			g_look_tried[look] = true;
			std::lock_guard mk(csf::g_mount_mx);
			const uintptr_t self = csf::g_platform.load();
			const int before = csf::g_nlive.load();
			if (self && csf::mount_live(self, path, kLookOrder + look, L"addon:secret-stage:" + std::to_wstring(look), "secret stage look " + std::to_string(look)) &&
				csf::g_nlive.load() > before)
				g_look_live[look] = before;
			else
				logf("secret: stage look %d could not be loaded into the game", look);
		}
	}
	for (int k = 1; k <= kLooks; ++k)
		if (const int i = g_look_live[k]; i >= 0)
		{
			const bool act = want && k == look;
			if (csf::g_live[i].active.exchange(act) != act)
				logf("secret: stage look %d %s", k, act ? "ON (the machine fight's lighting file answers)" : "off");
		}
	model_tick();
}

// v2.0 W6 6b step 4 M3 (2026-12-07): her own model. machine\machine_model.pak (tools/w6m/m3_build.py) holds a NEW full-body
// costume for the host character in NEW asset paths only (set CS_JAC_sb01 -> item -> her mesh with her bone lengths in
// its reference pose - the game builds the fighter's bone lengths from the worn mesh, so her size is the boss side's
// alone): nothing of Jack-7's is replaced. The pak answers only during the boss fight; the host's preset list gets ONE
// extra entry ("jac_sb01", after its last preset) for the same time and the boss side wears that preset slot - no other
// fight can ever ask for it. Missing pak / no free entry / online: the stand-in keeps the costume the fight chose.
namespace model {
constexpr uint32_t kOrder = 1450; // above the stage look (1400 +)
constexpr int kHostChar = 11;     // the stand-in host
const char kPreset[] = "jac_sb01";
int g_live = -1;
bool g_tried = false;
uintptr_t g_at = 0, g_old = 0; // the patched preset entry + what it held

bool mount()
{
	if (g_live >= 0 || g_tried)
		return g_live >= 0;
	g_tried = true;
	const std::wstring path = g_dir + L"machine\\machine_model.pak";
	if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
		return logf("secret: model file missing: the stand-in keeps its costume"), false;
	std::lock_guard mk(csf::g_mount_mx);
	const uintptr_t self = csf::g_platform.load();
	const int before = csf::g_nlive.load();
	if (self && csf::mount_live(self, path, kOrder, L"addon:secret-model", "secret model") && csf::g_nlive.load() > before)
		g_live = before;
	else
		logf("secret: model file could not be loaded into the game");
	return g_live >= 0;
}

void restore(const char *why)
{
	if (g_at)
	{
		uintptr_t cur = 0;
		if (t7::rd(g_at, cur) && cur == reinterpret_cast<uintptr_t>(kPreset))
			*reinterpret_cast<volatile uintptr_t *>(g_at) = g_old;
		g_at = 0;
		logf("secret: model preset entry restored (%s)", why);
	}
	if (g_live >= 0 && csf::g_live[g_live].active.exchange(false))
		logf("secret: model file off (%s)", why);
}
} // namespace model

void hudpic_kick(); // below
// game thread, gb::apply of the boss fight: the costume slot that dresses the boss side in her model, or -1
int model_slot()
{
	model::restore("a new machine fight");
	if (csf::online_now() || !model::mount())
		return -1;
	const uintptr_t data = gb::list_data(gb::kPresetTable);
	uint16_t count = 0;
	if (!data || !t7::rd(data + 8, count) || count > 128)
		return logf("secret: model - no preset list"), -1;
	for (uintptr_t e = data + 0x10, end = e + count * 0x198; e < end; e += 0x198)
	{
		uint16_t key = 0;
		if (!t7::rd(e, key) || (key & 0xFF) != model::kHostChar)
			continue;
		for (int n = 0; n < 49; ++n) // the first empty entry (the classic-costume tail included: a slot past every real one)
		{
			uintptr_t name = 0;
			char c = 0;
			if (!t7::rd(e + 8 + n * 8, name))
				break;
			if (name && t7::rd(name, c) && c)
				continue;
			model::g_at = e + 8 + n * 8, model::g_old = name;
			*reinterpret_cast<volatile uintptr_t *>(model::g_at) = reinterpret_cast<uintptr_t>(model::kPreset);
			csf::g_live[model::g_live].active = true;
			logf("secret: model on - preset entry %d, slot %d", n, gb::kSlotPreset1 + n);
			hudpic_kick(); // S8.12 / S8.13: her lifebar pictures (made on a thread of their own)
			return gb::kSlotPreset1 + n;
		}
		break;
	}
	logf("secret: model - no free preset entry");
	return -1;
}

// v2.0 W6 S8.12 / S8.13 (2026-12-12, Build 3): her own face and name picture at her lifebar. The game has a per-side
// override for both (the project log "S8b Build 3: research": the fight settings hold a face name at cfg +0x9A4 + slot * 0x80
// and a name-picture name at +0xAA4 + slot * 0x80, read by the lifebar's picture loader 0x4C4A30 for the CPU's side in
// the special-match fight types) - boss::hudp (secret_boss.hpp) switches it on for her side while that loader runs.
// The two pictures are NEW assets (HUD_CH_ICON_L / _R_<kCode>, HUD_CH_NAME_L / _R_<kCode>): copies of the host's own
// packages under a new numbered name with new pixels (stages_art.hpp rename_asset + put_picture), written to
// machine\machine_hud.pak when the boss fight is set up and mounted as a live entry that answers during the boss fight
// only. Nothing of the host's is replaced. The face = the author's machine\machinee.png (192 x 200, as it
// is on the left lifebar, mirrored on the right); the name = her screen name in the game's letters (nametitle.hpp) -
// a picture only: no file and no log line holds it as text. A picture that cannot be made leaves the host's own.
namespace hudpic {
constexpr uint32_t kOrder = 1460; // above her model
constexpr int kCode = 90;         // the pictures' number (the game has no picture with a plain number)
constexpr UINT kFaceW = 192, kFaceH = 200;
std::atomic<int> g_state{ 0 };    // 0 not made, 1 being made, 2 mounted, -1 failed
std::atomic<bool> g_face{ false }, g_name{ false }; // the pictures the file holds
int g_live = -1;

void make() // a thread of its own (the pak maker reads the game's paks)
{
	for (int t = 0; t < 600 && !(gbt::g_frames && csf::g_platform.load()); ++t)
		Sleep(100);
	const ULONGLONG t0 = GetTickCount64();
	std::vector<std::pair<std::string, std::vector<uint8_t>>> files;
	bool face = false, name = false;
	std::string why;
	{
		std::lock_guard aw(csf::g_artwork_mx);
		const std::map<std::string, csf::PakFile> &ix = csf::vanilla_ui();
		auto add = [&](const char *group, const std::vector<uint8_t> &px, UINT W, UINT H) {
			std::string rel = std::string("ui_common/texture2d/replaceimages/") + group + "/" + group + "_jac.uasset";
			for (char &c : rel)
				c = char(tolower(c));
			const auto it = ix.find(rel);
			std::vector<uint8_t> f;
			if (it == ix.end() || !csf::read_pak_file(it->second, f))
				return why = "the host's picture could not be read", false;
			if (!csf::rename_asset(f, group, kCode, true, why) || !csf::put_picture(f, px, W, H, why))
				return false;
			std::string nm = it->second.name; // the path as the game's own pak has it
			if (nm.rfind("../../../", 0) == 0)
				nm.erase(0, 9);
			nm = nm.substr(0, nm.find_last_of('/') + 1) + group + "_" + std::to_string(kCode) + ".uasset";
			files.push_back({ std::move(nm), std::move(f) });
			return true;
		};
		std::vector<uint8_t> px, png; // machinee.png from machine_media.pak or a loose file (machine_media.hpp, 2026-12-23)
		if (mmedia::read(L"machinee.png", png) && csf::load_image(L"", kFaceW, kFaceH, px, false, &png) && px.size() >= size_t(kFaceW) * kFaceH * 4)
		{
			std::vector<uint8_t> mir(px.size());
			for (UINT y = 0; y < kFaceH; ++y)
				for (UINT x = 0; x < kFaceW; ++x)
					memcpy(&mir[(size_t(y) * kFaceW + x) * 4], &px[(size_t(y) * kFaceW + (kFaceW - 1 - x)) * 4], 4);
			face = add("HUD_CH_ICON_L", px, kFaceW, kFaceH) && add("HUD_CH_ICON_R", mir, kFaceW, kFaceH);
			if (!face)
				logf("secret: lifebar face not made (%s)", why.c_str());
		}
		else
			logf("secret: lifebar face file missing or unreadable: the host's face stays");
		const size_t kept = face ? files.size() : 0;
		files.resize(kept);
		std::vector<uint8_t> sel, bl, br;
		if (nmpic::compose(csf::art_letters(), csf::title_text(screen_name()), sel, bl, br))
			name = add("HUD_CH_NAME_L", bl, nmpic::kBarW, nmpic::kBarH) && add("HUD_CH_NAME_R", br, nmpic::kBarW, nmpic::kBarH);
		if (!name)
			files.resize(kept), logf("secret: lifebar name picture not made (%s)", why.empty() ? "nothing to draw" : why.c_str());
	}
	if (files.empty())
		return void(g_state = -1);
	const std::wstring path = g_dir + L"machine\\machine_hud.pak";
	if (!csf::write_pak(path, files))
		return void((logf("secret: lifebar pictures could not be written"), g_state = -1));
	{
		std::lock_guard mk(csf::g_mount_mx);
		const uintptr_t self = csf::g_platform.load();
		const int before = csf::g_nlive.load();
		if (!(self && csf::mount_live(self, path, kOrder, L"addon:secret-hud", "secret lifebar pictures") && csf::g_nlive.load() > before))
			return void((logf("secret: lifebar pictures could not be loaded into the game"), g_state = -1));
		g_live = before;
	}
	g_face = face, g_name = name;
	csf::g_live[g_live].active = g_stage_want.load();
	logf("secret: lifebar pictures made and mounted (face %d, name %d, %zu file(s), %llu ms)", int(face), int(name), files.size(), GetTickCount64() - t0);
	g_state = 2;
}

// game thread, gb::apply of the boss fight
void kick()
{
	if (csf::online_now())
		return;
	int none = 0;
	if (g_state.compare_exchange_strong(none, 1))
		std::thread(make).detach();
	else if (g_state == 2)
		csf::g_live[g_live].active = true;
}

// game thread, the lifebar's picture loader: the pictures are there (a short wait while they are being made - the
// loader runs while the fight loads, seconds after the fight was set up)
bool ready()
{
	if (csf::online_now())
		return false;
	for (int t = 0; t < 300 && g_state == 1; ++t)
		Sleep(10);
	return g_state == 2 && csf::g_live[g_live].active.load();
}

// the name the fight settings get for a lifebar slot (0 left / 1 right): ours, or the host's own where ours is missing
void names(int slot, char *icon, char *name, size_t n)
{
	const char lr = slot ? 'R' : 'L';
	if (g_face)
		snprintf(icon, n, "HUD_CH_ICON_%c_%d", lr, kCode);
	else
		snprintf(icon, n, "HUD_CH_ICON_%c_JAC", lr);
	if (g_name)
		snprintf(name, n, "HUD_CH_NAME_%c_%d", lr, kCode);
	else
		snprintf(name, n, "HUD_CH_NAME_%c_JAC", lr);
}

void tick() // game thread, once a frame
{
	static bool cleaned = false;
	if (!cleaned) // last session's file (made only in a session that reached the boss fight)
	{
		cleaned = true;
		if (g_state == 0)
			DeleteFileW(csf::lp(g_dir + L"machine\\machine_hud.pak").c_str());
	}
	if (g_state == 2 && !g_stage_want && csf::g_live[g_live].active.exchange(false))
		logf("secret: lifebar pictures off (the machine fight is over)");
}
} // namespace hudpic

void hudpic_kick() { hudpic::kick(); }

// game thread, once a frame (stage_tick): everything back once the boss fight is over
void model_tick()
{
	hudpic::tick();
	if (!g_stage_want && (model::g_at || (model::g_live >= 0 && csf::g_live[model::g_live].active.load())))
		model::restore("the machine fight is over");
}

} // namespace secret
