// v2.0 W2 (2026-11-23): drawing UNDER the game's UI. The Ghost Tournament's WINNER! artwork has to sit behind the game's
// Treasure chest movie (author: "the winner artwork stays behind and the chests play in front of it"), but the overlay
// draws at Present, on top of everything. Recon (the project log 2026-11-23, dev keys removed):
//  - every draw runs on the render thread (= the Present thread); the UE4 RHI command list is replayed by the executor
//    exe+0xBFDD50(?, list) (loop at 0xBFE470: next = [cmd], then [cmd+8](list, cmd))
//  - the 3D scene is executed from exe+0xC52CF8 (scene renderer); the Scaleform movies are recorded afterwards and
//    executed together, normally by the flush inside the Scaleform render function exe+0xF83550 (once per frame)
//  - UE 4.14 command = { Next, ExecuteAndDestruct(list, cmd) }; list: Root +0, CommandLink +8, NumCommands +0x14
//  So our own command is put at the HEAD of the first immediate-list execution after the scene's (fallback: at
//  0xF83550's entry): it runs after the 3D scene and before every UI movie. Author's test with coloured boxes: 1316 of
//  1316 frames right after the scene, no flicker (placed only at 0xF83550's entry, 8 of 2236 frames were late).
// The layer is an ImGui draw list built at Present (frame N) and drawn by the command in frame N+1, with the ImGui
// DX11 backend (it saves and restores the device state it touches, so the RHI's state cache stays right).
#pragma once

namespace underlay {

constexpr uintptr_t kExec = 0xBFDD50, kSfRender = 0xF83550, kSceneRet = 0xC52CF8;

struct Cmd { Cmd *next; void(__fastcall *exec)(uintptr_t, Cmd *); };
Cmd g_cmds[4];
int g_cmd_i = 0;

ImDrawList *g_dl = nullptr;   // the layer (built at Present)
ImVec2 g_ds{};
bool g_ready = false;         // g_dl holds this frame's layer
std::atomic<bool> g_want{ false }; // someone draws under the UI (set by the overlay at Present)
ID3D11RenderTargetView *(*g_rtv)() = nullptr; // the back buffer's view (overlay.hpp)
ID3D11DeviceContext *(*g_ctx)() = nullptr;
DWORD g_tid = 0;              // the thread that built the layer
std::atomic<ULONGLONG> g_last_run{ 0 };
bool g_pending = false, g_scene_done = false;
uintptr_t g_imm_list = 0;
bool g_hooked = false;
// 2026-12-13 (author: Team Battle dots 6-8 vanished for whole fights on Blossom Shrine): when a scene execution comes
// AFTER our command in a frame (a stage that renders its scene in two parts - e.g. a reflection pass first), the second
// part paints over the layer. Then the command goes in at the Scaleform render's start instead (after every scene part,
// right before the UI) until the scene stops for half a second (a loading screen: the next stage may be different).
bool g_ran = false;            // our command ran in this frame
bool g_scene_after = false;    // a scene execution came after it in this frame
bool g_scene_seen = false;     // a scene execution in this frame (only watched in the late placement)
bool g_late = false;           // use the Scaleform-start placement
int g_no_scene = 0;            // frames in a row without a scene (late placement)
// 2026-12-20 (author: flicker on the machine's result screen - chest + unlock window): ONE such frame at a screen change (her result screen closing)
// switched to the late placement for good (the main menu always has a scene), and the late placement is now and then a frame late = the layer
// over the chest. Now: late only after kAfterFrames frames in a row with a scene part after the layer (a two-part stage does it every frame),
// and every new screen of ours starts in the normal placement again (fresh()).
constexpr int kAfterFrames = 3;
int g_after_n = 0;             // frames in a row with a scene part after the layer

// characters in front of the HUD (cohud.hpp): its copy at the scene's end + a frame it needs the command for
bool (*g_co_want)() = nullptr;
bool (*g_co_scene_end)() = nullptr;

bool alive() { return g_hooked && GetTickCount64() - g_last_run < 200; } // the command really ran lately
// 2026-12-20 (author: brightness flicker on the machine's result screen while the chest's lightning strikes): per-frame counts, logged by the overlay
int g_n_ran = 0, g_n_missed = 0, g_n_thread = 0, g_n_empty = 0;

void __fastcall run(uintptr_t, Cmd *)
{
	if (g_co_scene_end && g_co_scene_end()) // (before the layer: the mod's own pictures go behind the characters)
		g_ran = true, g_last_run = GetTickCount64();
	if (g_ready && g_dl && GetCurrentThreadId() != g_tid)
		++g_n_thread;
	if (!g_ready || !g_dl || GetCurrentThreadId() != g_tid || !g_rtv || !g_ctx)
		return;
	g_last_run = GetTickCount64(); // ran (an empty layer too: the overlay then draws under the UI again)
	g_ran = true;
	if (g_dl->CmdBuffer.Size == 0 || g_dl->VtxBuffer.Size == 0)
		return void(++g_n_empty);
	ID3D11RenderTargetView *rtv = g_rtv();
	ID3D11DeviceContext *ctx = g_ctx();
	if (!rtv || !ctx)
		return;
	ImDrawData dd;
	dd.Valid = true, dd.DisplayPos = ImVec2(0, 0), dd.DisplaySize = g_ds, dd.FramebufferScale = ImVec2(1, 1);
	dd.Textures = nullptr; // the fonts / images are already on the GPU (the overlay's frame)
	dd.AddDrawList(g_dl);
	ID3D11RenderTargetView *old_rtv = nullptr;
	ID3D11DepthStencilView *old_dsv = nullptr;
	ctx->OMGetRenderTargets(1, &old_rtv, &old_dsv);
	ctx->OMSetRenderTargets(1, &rtv, nullptr);
	ImGui_ImplDX11_RenderDrawData(&dd);
	ctx->OMSetRenderTargets(1, &old_rtv, old_dsv);
	if (old_rtv) old_rtv->Release();
	if (old_dsv) old_dsv->Release();
	g_last_run = GetTickCount64();
}

void prepend(uintptr_t list)
{
	Cmd *c = &g_cmds[g_cmd_i++ % 4];
	*c = { nullptr, &run };
	auto &root = *reinterpret_cast<Cmd **>(list);
	auto &link = *reinterpret_cast<Cmd ***>(list + 8);
	c->next = root;
	if (link == &root)
		link = &c->next;
	root = c;
	++*reinterpret_cast<uint32_t *>(list + 0x14);
	g_pending = false;
}

using Exec_t = void(__fastcall *)(uintptr_t, uintptr_t);
Exec_t g_exec_orig = nullptr;
void __fastcall exec_hook(uintptr_t a, uintptr_t list)
{
	if (!g_pending)
	{
		if ((g_ran && !g_scene_after) || (g_late && !g_scene_seen)) // a scene part after our command? any scene at all?
		{
			void *st[6];
			const USHORT n = RtlCaptureStackBackTrace(1, 6, st, nullptr);
			for (USHORT i = 0; i < n; ++i)
				if (uintptr_t(st[i]) - t7::exe_base() == kSceneRet)
					g_scene_after |= g_ran, g_scene_seen = true;
		}
		return g_exec_orig(a, list);
	}
	void *st[6];
	const USHORT n = RtlCaptureStackBackTrace(1, 6, st, nullptr);
	bool scene = false;
	for (USHORT i = 0; i < n; ++i)
		scene |= uintptr_t(st[i]) - t7::exe_base() == kSceneRet;
	if (!scene && g_scene_done && !g_late && list == g_imm_list && *reinterpret_cast<uintptr_t *>(list))
		prepend(list);
	g_exec_orig(a, list);
	if (scene)
		g_scene_done = true, g_scene_after |= g_ran, g_scene_seen = true;
}
using Sf_t = void(__fastcall *)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint8_t, uint8_t);
Sf_t g_sf_orig = nullptr;
void __fastcall sf_hook(uintptr_t a, uintptr_t list, uintptr_t c, uintptr_t d, uint8_t e, uint8_t f)
{
	g_imm_list = list;
	if (g_pending)
		prepend(list); // fallback: nothing ran after the scene yet
	g_sf_orig(a, list, c, d, e, f);
}

// Present thread, after the overlay has built the layer (or not): arms the command for the next frame
void on_present(bool have_layer)
{
	g_after_n = g_scene_after && !g_late ? g_after_n + 1 : 0;
	if (g_after_n >= kAfterFrames)
		g_late = true, g_no_scene = 0, g_after_n = 0, logf("underlay: a scene part ran after the layer (%d frames in a row) - the layer goes in at the UI's start (this stage)", kAfterFrames);
	else if (g_late)
	{
		g_no_scene = g_scene_seen ? 0 : g_no_scene + 1;
		if (g_no_scene >= 30)
			g_late = false, logf("underlay: no scene for 0.5 s - back to the placement right after the scene");
	}
	if (g_ready)
		++(g_ran ? g_n_ran : g_n_missed); // the layer armed last frame: did its command run?
	g_ran = false, g_scene_after = false, g_scene_seen = false;
	g_ready = have_layer;
	g_tid = GetCurrentThreadId();
	const bool co = g_co_want && g_co_want();
	g_pending = (have_layer || co) && g_hooked;
	g_scene_done = false;
}
// Present thread: a screen of ours begins (the machine's result screen, the WINNER! screen) - the normal placement again; a two-part stage switches back
// within kAfterFrames frames
void fresh(const char *what)
{
	if (g_late)
		logf("underlay: %s - back to the placement right after the scene", what);
	g_late = false, g_after_n = 0, g_no_scene = 0;
}
// Present thread, inside an ImGui frame: a fresh layer to draw into
ImDrawList *begin(ImVec2 ds)
{
	if (!g_dl)
		g_dl = IM_NEW(ImDrawList)(ImGui::GetDrawListSharedData());
	g_dl->_ResetForNewFrame();
	g_dl->PushClipRect(ImVec2(0, 0), ds);
	g_dl->PushTexture(ImGui::GetIO().Fonts->TexRef);
	g_ds = ds;
	return g_dl;
}

void install()
{
	const uintptr_t base = t7::exe_base();
	void *ex = reinterpret_cast<void *>(base + kExec), *sf = reinterpret_cast<void *>(base + kSfRender);
	static const uint8_t epro[] = { 0x40, 0x55, 0x56, 0x57, 0x41, 0x57 }, spro[] = { 0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x57 };
	g_hooked = coex::cmp(ex, epro, sizeof epro) == 0 && coex::cmp(sf, spro, sizeof spro) == 0 &&
		MH_CreateHook(ex, reinterpret_cast<void *>(&exec_hook), reinterpret_cast<void **>(&g_exec_orig)) == MH_OK &&
		MH_CreateHook(sf, reinterpret_cast<void *>(&sf_hook), reinterpret_cast<void **>(&g_sf_orig)) == MH_OK &&
		MH_EnableHook(ex) == MH_OK && MH_EnableHook(sf) == MH_OK;
	logf("underlay: %s", g_hooked ? "hooked (drawing under the game's UI available)" : "OFF (unexpected code) - the WINNER! screen draws on top");
}

} // namespace underlay
