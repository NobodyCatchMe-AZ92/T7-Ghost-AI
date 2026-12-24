// v2.0 (author 2026-12-24): "Draw characters in front of the HUD" - F1 > HUD & Screen Modifiers, off by default, every mode,
// online too (only this PC's picture changes). The characters go in front of the lifebar HUD (lifebars, rage, gauges, names,
// account icons, wins, simple-controls assist) and stay behind the round messages, the pause menu, the result screens, the
// Practice panels and every other menu. The mod's own drawings under the UI (team dots, tournament pictures) go behind the
// characters like the lifebars (author's answer 3).
// Research: the research notes section 19 (the dev probe, cohud_probe.hpp, was removed 2026-12-24 - in git history before that):
//  - the fighters' pixels = GBufferA's alpha (the 2nd target of the 6-target GBuffer pass, R10G10B10A2): 1/3 = player 1,
//    2/3 = player 2, 0 = everything else
//  - the UI movies are recorded in order by exe+0xF40850 (renderer, RHI list, the render command's own per-frame item list),
//    one Renderer2D::Display (exe+0x1DE1AC0) each, which only queues - the drawing is emitted at the call's end scene; "Round 1" / "Fight!" (SW_UI_GameMessage) is FIRST in that list
// How: at the 3D scene's end (underlay's command, before the mod's own layer) the screen and GBufferA are copied; the item
// list is put in the order [lifebar HUD movies] [everything else] (the round messages then come after the lifebars - they
// never overlap them) and drawn in two calls (lifebar HUD, then the rest); our RHI command goes into the list between them and draws
// the copied characters back over the lifebars through the softened mask.
#pragma once

#include <d3dcompiler.h>

namespace cohud {

std::atomic<bool> g_on{ false };
// a full screen of the mod's own drawn under the game's UI is up (the Ghost Tournament's WINNER! screen, the machine's result screen,
// their black fades included; set by the overlay every frame): the characters are NOT put back over it (author's clean-install test
// 2026-12-25: the fighters showed in front of her win screen - the screen sits in the lifebars' layer)
std::atomic<bool> g_cover{ false };

std::wstring ini_path() { return g_dir + L"t7ghost.ini"; }
constexpr int kDefault = 0; // off by default (author; the dev build's test default ON ended 2026-12-24 after the author's test passed)
void load() { g_on = GetPrivateProfileIntW(L"modifiers", L"characters_over_hud", kDefault, ini_path().c_str()) != 0; }
void set(bool on) // F1 > HUD & Screen Modifiers
{
	g_on = on;
	WritePrivateProfileStringW(L"modifiers", L"characters_over_hud", on ? L"1" : L"0", ini_path().c_str());
	logf("cohud: characters in front of the HUD %s", on ? "ON" : "off");
}

constexpr uintptr_t kList = 0xF40850, kListRet = 0xF412BC;
constexpr int kItem = 0xC0, kMaxItems = 64;

uint64_t g_frame = 1;        // Presents (the render thread)
ID3D11Texture2D *g_gba = nullptr; // GBufferA, AddRef'd
uint64_t g_gba_frame = 0;    // seen bound in this frame
D3D11_VIEWPORT g_gba_vp{};   // the scene's viewport on it: one set WHILE the GBuffer targets are bound (else the whole texture)
bool g_want_vp = false;     // the GBuffer targets are bound now
float g_gba_w = 0, g_gba_h = 0; // its size
// 2026-12-24 author's test 1: the mask was twice too big and shifted right / down - the first viewport after the bind was a later
// half-size pass (960x540); now only a viewport set while the GBuffer targets are still bound counts, and only a sane one
uint64_t g_copy_frame = 0;   // the copies hold this frame's scene
int g_n_drawn = 0, g_n_list = 0; // per second, for the log
// (author's report 2026-12-24, Jack-7 in Survival: the lifebar in front of him for about one frame, about once a second) the scene, its copy and the
// HUD's list must belong to one frame - counted by Presents. A Present between the scene and the HUD (or the copy) failed that test and the HUD was
// drawn the game's way for that frame. Now one Present in between is allowed (the scene of the frame before at most); counted for the log.
bool recent(uint64_t f) { return f && g_frame - f <= 1; }
int g_n_late[3] = {}; // the copy / the HUD's list / our drawing: a Present after the scene (or the copy)
// (the author's next test saw no flicker and none of those frames - kept, and two more counts for when it comes back: a HUD list in a fight with no
// scene in the last Presents (2-10 back), and one with the scene but no lifebar movie in it)
int g_n_gap = 0, g_n_nohud = 0;

// ---- D3D11 resources (created on the render thread)
ID3D11Texture2D *g_scr = nullptr, *g_msk = nullptr;
ID3D11ShaderResourceView *g_scr_srv = nullptr, *g_msk_srv = nullptr;
ID3D11VertexShader *g_vs = nullptr;
ID3D11PixelShader *g_ps = nullptr;
ID3D11SamplerState *g_smp = nullptr;
ID3D11BlendState *g_bs = nullptr;
ID3D11RasterizerState *g_rs = nullptr;
ID3D11DepthStencilState *g_dss = nullptr;
ID3D11Buffer *g_cb = nullptr;
bool g_res_failed = false;

template <class T> void rel(T *&p)
{
	if (p)
		p->Release(), p = nullptr;
}
DXGI_FORMAT typed(DXGI_FORMAT f)
{
	switch (f)
	{
	case DXGI_FORMAT_R10G10B10A2_TYPELESS: return DXGI_FORMAT_R10G10B10A2_UNORM;
	case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
	case DXGI_FORMAT_B8G8R8A8_TYPELESS: return DXGI_FORMAT_B8G8R8A8_UNORM;
	case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
	default: return f;
	}
}

const char kHlsl[] = R"(
Texture2D S : register(t0);
Texture2D M : register(t1);
SamplerState P : register(s0);
cbuffer C : register(b0) { float4 xf; float4 px; };
struct V { float4 p : SV_Position; float2 uv : TEXCOORD0; };
V vs(uint id : SV_VertexID)
{
	V o;
	o.uv = float2((id << 1) & 2, id & 2);
	o.p = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
	return o;
}
float4 ps(V i) : SV_Target
{
	float2 m = i.uv * xf.xy + xf.zw;
	float a = 0;
	[unroll] for (int y = -1; y <= 1; ++y)
		[unroll] for (int x = -1; x <= 1; ++x)
			a += M.SampleLevel(P, m + float2(x, y) * px.xy, 0).a > 0.1 ? 1.0 : 0.0;
	a = saturate(a / 9.0 * 1.5);
	if (a <= 0)
		discard;
	return float4(S.SampleLevel(P, i.uv, 0).rgb, a);
}
)";

bool make_shared(ID3D11Device *dev)
{
	if (g_ps || g_res_failed)
		return g_ps != nullptr;
	ID3DBlob *vb = nullptr, *pb = nullptr, *err = nullptr;
	bool ok = SUCCEEDED(D3DCompile(kHlsl, sizeof kHlsl - 1, "cohud", nullptr, nullptr, "vs", "vs_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &vb, &err)) &&
		SUCCEEDED(D3DCompile(kHlsl, sizeof kHlsl - 1, "cohud", nullptr, nullptr, "ps", "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &pb, &err)) &&
		SUCCEEDED(dev->CreateVertexShader(vb->GetBufferPointer(), vb->GetBufferSize(), nullptr, &g_vs)) &&
		SUCCEEDED(dev->CreatePixelShader(pb->GetBufferPointer(), pb->GetBufferSize(), nullptr, &g_ps));
	if (err)
		logf("cohud: shader: %.300s", static_cast<const char *>(err->GetBufferPointer())), err->Release();
	rel(vb), rel(pb);
	D3D11_SAMPLER_DESC sd{};
	sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
	sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	sd.MaxLOD = D3D11_FLOAT32_MAX;
	D3D11_BLEND_DESC bd{};
	bd.RenderTarget[0].BlendEnable = TRUE;
	bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA, bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA, bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO, bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE, bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
	D3D11_RASTERIZER_DESC rd{};
	rd.FillMode = D3D11_FILL_SOLID, rd.CullMode = D3D11_CULL_NONE, rd.DepthClipEnable = TRUE;
	D3D11_DEPTH_STENCIL_DESC dd{};
	dd.DepthEnable = FALSE, dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO, dd.DepthFunc = D3D11_COMPARISON_ALWAYS, dd.StencilEnable = FALSE;
	D3D11_BUFFER_DESC cd{};
	cd.ByteWidth = 32, cd.Usage = D3D11_USAGE_DYNAMIC, cd.BindFlags = D3D11_BIND_CONSTANT_BUFFER, cd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	ok = ok && SUCCEEDED(dev->CreateSamplerState(&sd, &g_smp)) && SUCCEEDED(dev->CreateBlendState(&bd, &g_bs)) &&
		SUCCEEDED(dev->CreateRasterizerState(&rd, &g_rs)) && SUCCEEDED(dev->CreateDepthStencilState(&dd, &g_dss)) &&
		SUCCEEDED(dev->CreateBuffer(&cd, nullptr, &g_cb));
	if (!ok)
	{
		g_res_failed = true;
		rel(g_vs), rel(g_ps), rel(g_smp), rel(g_bs), rel(g_rs), rel(g_dss), rel(g_cb);
		logf("cohud: could not make the drawing resources - the option does nothing");
	}
	else
		logf("cohud: drawing resources ready");
	return ok;
}
// our copy of a texture (same size and format), remade when that changes
bool copy_of(ID3D11Device *dev, ID3D11Texture2D *src, ID3D11Texture2D *&dst, ID3D11ShaderResourceView *&srv)
{
	D3D11_TEXTURE2D_DESC s;
	src->GetDesc(&s);
	if (s.SampleDesc.Count != 1)
		return false;
	if (dst)
	{
		D3D11_TEXTURE2D_DESC d;
		dst->GetDesc(&d);
		if (d.Width == s.Width && d.Height == s.Height && d.Format == s.Format && d.MipLevels == s.MipLevels && d.ArraySize == s.ArraySize)
			return srv != nullptr;
		rel(srv), rel(dst);
	}
	D3D11_TEXTURE2D_DESC d = s;
	d.Usage = D3D11_USAGE_DEFAULT, d.BindFlags = D3D11_BIND_SHADER_RESOURCE, d.CPUAccessFlags = 0, d.MiscFlags = 0;
	if (FAILED(dev->CreateTexture2D(&d, nullptr, &dst)))
		return dst = nullptr, false;
	D3D11_SHADER_RESOURCE_VIEW_DESC v{};
	v.Format = typed(s.Format), v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D, v.Texture2D.MipLevels = 1;
	if (FAILED(dev->CreateShaderResourceView(dst, &v, &srv)))
		return rel(dst), srv = nullptr, false;
	logf("cohud: copy texture %ux%u format %u", s.Width, s.Height, unsigned(s.Format));
	return true;
}

// ---- 1. GBufferA: seen when the 6-target GBuffer pass is bound (OMSetRenderTargets, the immediate context)
using OmSet_t = void(STDMETHODCALLTYPE *)(ID3D11DeviceContext *, UINT, ID3D11RenderTargetView *const *, ID3D11DepthStencilView *);
using RsVp_t = void(STDMETHODCALLTYPE *)(ID3D11DeviceContext *, UINT, const D3D11_VIEWPORT *);
OmSet_t g_om = nullptr;
RsVp_t g_vp = nullptr;
void note_gbuffer(ID3D11RenderTargetView *v)
{
	ID3D11Resource *r = nullptr;
	v->GetResource(&r);
	ID3D11Texture2D *t = nullptr;
	if (r && SUCCEEDED(r->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void **>(&t))) && t)
	{
		D3D11_TEXTURE2D_DESC d;
		t->GetDesc(&d);
		if (d.Format == DXGI_FORMAT_R10G10B10A2_UNORM || d.Format == DXGI_FORMAT_R10G10B10A2_TYPELESS)
		{
			if (t != g_gba)
			{
				rel(g_gba);
				g_gba = t, t->AddRef();
			}
			g_gba_frame = g_frame, g_want_vp = true;
			g_gba_w = float(d.Width), g_gba_h = float(d.Height);
			g_gba_vp = { 0, 0, g_gba_w, g_gba_h, 0, 1 };
		}
		t->Release();
	}
	if (r)
		r->Release();
}
void STDMETHODCALLTYPE om_hook(ID3D11DeviceContext *c, UINT n, ID3D11RenderTargetView *const *rtv, ID3D11DepthStencilView *dsv)
{
	g_want_vp = false; // (any other target: its viewports are not the scene's)
	if (n == 6 && rtv && rtv[0] && rtv[1] && dsv && g_on.load(std::memory_order_relaxed))
		note_gbuffer(rtv[1]);
	g_om(c, n, rtv, dsv);
}
void STDMETHODCALLTYPE vp_hook(ID3D11DeviceContext *c, UINT n, const D3D11_VIEWPORT *v)
{
	if (g_want_vp && n && v && v[0].Width >= g_gba_w * 0.25f && v[0].Height >= g_gba_h * 0.25f && v[0].TopLeftX >= 0 && v[0].TopLeftY >= 0 &&
		v[0].TopLeftX + v[0].Width <= g_gba_w + 1 && v[0].TopLeftY + v[0].Height <= g_gba_h + 1)
	{
		static D3D11_VIEWPORT said{};
		if (memcmp(&said, &v[0], sizeof said))
			said = v[0], logf("cohud: the scene's viewport on the mask: %.0f,%.0f %.0fx%.0f (mask %.0fx%.0f)", v[0].TopLeftX, v[0].TopLeftY, v[0].Width,
				v[0].Height, g_gba_w, g_gba_h);
		g_gba_vp = v[0];
	}
	g_vp(c, n, v);
}

// ---- 2. the 3D scene's end (underlay's command; before the mod's own layer): copy the screen and GBufferA
bool scene_end()
{
	if (!g_on.load(std::memory_order_relaxed) || g_cover.load(std::memory_order_relaxed) || !recent(g_gba_frame) || !g_gba || !underlay::g_ctx ||
		!underlay::g_rtv)
		return false;
	if (g_gba_frame != g_frame)
		++g_n_late[0];
	ID3D11DeviceContext *ctx = underlay::g_ctx();
	ID3D11RenderTargetView *bbv = ctx ? underlay::g_rtv() : nullptr;
	if (!bbv)
		return false;
	ID3D11Device *dev = nullptr;
	ctx->GetDevice(&dev);
	ID3D11Resource *r = nullptr;
	bbv->GetResource(&r);
	ID3D11Texture2D *bb = nullptr;
	bool ok = dev && r && SUCCEEDED(r->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void **>(&bb))) && bb && make_shared(dev) &&
		copy_of(dev, bb, g_scr, g_scr_srv) && copy_of(dev, g_gba, g_msk, g_msk_srv);
	if (ok)
	{
		ctx->CopyResource(g_scr, bb);
		ctx->CopyResource(g_msk, g_gba);
		g_copy_frame = g_frame;
	}
	rel(bb), rel(r), rel(dev);
	return ok;
}

// ---- 3. drawing the copy back (our RHI command, between the lifebar movies and the rest)
struct State
{
	UINT nvp = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE, nsc = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	D3D11_VIEWPORT vp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
	D3D11_RECT sc[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
	ID3D11RasterizerState *rs = nullptr;
	ID3D11BlendState *bs = nullptr;
	FLOAT bf[4]{};
	UINT sm = 0, sref = 0;
	ID3D11DepthStencilState *ds = nullptr;
	ID3D11RenderTargetView *rtv[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
	ID3D11DepthStencilView *dsv = nullptr;
	ID3D11ShaderResourceView *srv[2]{};
	ID3D11SamplerState *smp = nullptr;
	ID3D11Buffer *pscb = nullptr;
	ID3D11PixelShader *ps = nullptr;
	ID3D11VertexShader *vs = nullptr;
	ID3D11GeometryShader *gs = nullptr;
	ID3D11HullShader *hs = nullptr;
	ID3D11DomainShader *dsh = nullptr;
	ID3D11ClassInstance *psi[256], *vsi[256], *gsi[256], *hsi[256], *dsi[256];
	UINT npsi = 256, nvsi = 256, ngsi = 256, nhsi = 256, ndsi = 256;
	D3D11_PRIMITIVE_TOPOLOGY topo{};
	ID3D11InputLayout *il = nullptr;
};
State g_st;
void save(ID3D11DeviceContext *c, State &s)
{
	s.nvp = s.nsc = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	s.npsi = s.nvsi = s.ngsi = s.nhsi = s.ndsi = 256;
	c->RSGetViewports(&s.nvp, s.vp), c->RSGetScissorRects(&s.nsc, s.sc), c->RSGetState(&s.rs);
	c->OMGetBlendState(&s.bs, s.bf, &s.sm), c->OMGetDepthStencilState(&s.ds, &s.sref);
	c->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, s.rtv, &s.dsv);
	c->PSGetShaderResources(0, 2, s.srv), c->PSGetSamplers(0, 1, &s.smp), c->PSGetConstantBuffers(0, 1, &s.pscb);
	c->PSGetShader(&s.ps, s.psi, &s.npsi), c->VSGetShader(&s.vs, s.vsi, &s.nvsi), c->GSGetShader(&s.gs, s.gsi, &s.ngsi);
	c->HSGetShader(&s.hs, s.hsi, &s.nhsi), c->DSGetShader(&s.dsh, s.dsi, &s.ndsi);
	c->IAGetPrimitiveTopology(&s.topo), c->IAGetInputLayout(&s.il);
}
void restore(ID3D11DeviceContext *c, State &s)
{
	c->RSSetViewports(s.nvp, s.vp), c->RSSetScissorRects(s.nsc, s.sc), c->RSSetState(s.rs);
	c->OMSetBlendState(s.bs, s.bf, s.sm), c->OMSetDepthStencilState(s.ds, s.sref);
	c->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, s.rtv, s.dsv);
	c->PSSetShaderResources(0, 2, s.srv), c->PSSetSamplers(0, 1, &s.smp), c->PSSetConstantBuffers(0, 1, &s.pscb);
	c->PSSetShader(s.ps, s.psi, s.npsi), c->VSSetShader(s.vs, s.vsi, s.nvsi), c->GSSetShader(s.gs, s.gsi, s.ngsi);
	c->HSSetShader(s.hs, s.hsi, s.nhsi), c->DSSetShader(s.dsh, s.dsi, s.ndsi);
	c->IASetPrimitiveTopology(s.topo), c->IASetInputLayout(s.il);
	for (IUnknown *u : std::initializer_list<IUnknown *>{ s.rs, s.bs, s.ds, s.dsv, s.srv[0], s.srv[1], s.smp, s.pscb, s.ps, s.vs, s.gs, s.hs, s.dsh, s.il })
		if (u)
			u->Release();
	for (ID3D11RenderTargetView *v : s.rtv)
		if (v)
			v->Release();
	for (UINT i = 0; i < s.npsi; ++i) if (s.psi[i]) s.psi[i]->Release();
	for (UINT i = 0; i < s.nvsi; ++i) if (s.vsi[i]) s.vsi[i]->Release();
	for (UINT i = 0; i < s.ngsi; ++i) if (s.gsi[i]) s.gsi[i]->Release();
	for (UINT i = 0; i < s.nhsi; ++i) if (s.hsi[i]) s.hsi[i]->Release();
	for (UINT i = 0; i < s.ndsi; ++i) if (s.dsi[i]) s.dsi[i]->Release();
	s = State{};
}
void composite()
{
	if (!g_on.load(std::memory_order_relaxed) || !recent(g_copy_frame) || !g_scr_srv || !g_msk_srv || !g_ps || !underlay::g_ctx || !underlay::g_rtv)
		return;
	if (g_copy_frame != g_frame)
		++g_n_late[2];
	ID3D11DeviceContext *c = underlay::g_ctx();
	ID3D11RenderTargetView *rtv = c ? underlay::g_rtv() : nullptr;
	if (!rtv)
		return;
	D3D11_TEXTURE2D_DESC sd, md;
	g_scr->GetDesc(&sd), g_msk->GetDesc(&md);
	D3D11_MAPPED_SUBRESOURCE m{};
	if (FAILED(c->Map(g_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
		return;
	// screen uv -> the mask's texels: the scene's viewport on GBufferA (normally the whole texture)
	const float mw = float(md.Width), mh = float(md.Height);
	const float k[8] = { g_gba_vp.Width / mw, g_gba_vp.Height / mh, g_gba_vp.TopLeftX / mw, g_gba_vp.TopLeftY / mh, 1.0f / mw, 1.0f / mh, 0, 0 };
	memcpy(m.pData, k, sizeof k);
	c->Unmap(g_cb, 0);
	save(c, g_st);
	const D3D11_VIEWPORT vp{ 0, 0, float(sd.Width), float(sd.Height), 0, 1 };
	c->RSSetViewports(1, &vp), c->RSSetState(g_rs);
	const FLOAT bf[4]{};
	c->OMSetBlendState(g_bs, bf, 0xFFFFFFFF), c->OMSetDepthStencilState(g_dss, 0);
	c->OMSetRenderTargets(1, &rtv, nullptr);
	ID3D11ShaderResourceView *srv[2] = { g_scr_srv, g_msk_srv };
	c->PSSetShaderResources(0, 2, srv), c->PSSetSamplers(0, 1, &g_smp), c->PSSetConstantBuffers(0, 1, &g_cb);
	c->VSSetShader(g_vs, nullptr, 0), c->PSSetShader(g_ps, nullptr, 0), c->GSSetShader(nullptr, nullptr, 0);
	c->HSSetShader(nullptr, nullptr, 0), c->DSSetShader(nullptr, nullptr, 0);
	c->IASetInputLayout(nullptr), c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	c->Draw(3, 0);
	restore(c, g_st);
	++g_n_drawn;
}
underlay::Cmd g_cmds[8];
int g_cmd_i = 0;
void __fastcall cmd_exec(uintptr_t, underlay::Cmd *) { composite(); }
void append(uintptr_t list) // UE 4.14 list: Root +0, CommandLink +8, NumCommands +0x14
{
	underlay::Cmd *c = &g_cmds[g_cmd_i++ % 8];
	*c = { nullptr, &cmd_exec };
	auto &link = *reinterpret_cast<underlay::Cmd ***>(list + 8);
	*link = c, link = &c->next;
	++*reinterpret_cast<uint32_t *>(list + 0x14);
}

// ---- 4. the movie order: which movies are the lifebar HUD (by the wrapper's +0x50 = item+0x80; refreshed now and then)
bool behind_name(const std::wstring &path)
{
	const size_t sl = path.find_last_of(L"/.");
	const std::wstring n = sl == std::wstring::npos ? path : path.substr(sl + 1);
	return n == L"SW_UI_HUD" || n == L"SW_UI_PlayerInformation" || n == L"SW_UI_HUD_Gauge" || n == L"SW_UI_HUD_Assist" ||
		n == L"SW_UI_HUD_TreasureBattle" || n.rfind(L"SW_UI_HUD_Rage", 0) == 0;
}
std::vector<std::pair<uint64_t, bool>> g_cls; // [wrapper+0x50] -> behind
ULONGLONG g_cls_at = 0;
void refresh_classes()
{
	g_cls.clear();
	tourney::for_each_loaded_movie([&](uintptr_t w, const std::wstring &n) {
		uint64_t mw = 0;
		if (t7::rd(w + 0x50, mw) && mw)
			g_cls.push_back({ mw, behind_name(n) });
	});
	g_cls_at = GetTickCount64();
}
int class_of(uint64_t mw) // 1 behind, 0 front, -1 unknown
{
	for (const auto &[k, b] : g_cls)
		if (k == mw)
			return b ? 1 : 0;
	return -1;
}

using List_t = void(__fastcall *)(uintptr_t, uintptr_t, uintptr_t);
List_t g_list_orig = nullptr;
bool g_in_list = false;
uint8_t g_tmp[kItem * kMaxItems];
// 2026-12-24 author's test 2 (Arcade: the characters stayed behind the lifebars, though our command ran): a movie's Display only QUEUES
// its drawing - the queue is emitted at the call's end (renderer virtual +0x80 = end scene), so a command put in at a Display came
// before the lifebars' drawing (probe round 4: the back buffer at our draw had no HUD at all). Now the list is drawn in TWO calls of
// 0xF40850, each a whole begin / end scene like the game's own: [lifebar HUD] - our command - [the rest]. The renderer's display counter
// (exe+0x375D3A0 -> +0xD8, raised once per flagged call) is put back by one before the second call: it counts once per frame as before.
constexpr uintptr_t kCounterGlobal = 0x375D3A0;

// the item list in the order [lifebar HUD] [the rest]; returns how many lifebar HUD movies come first (0 = none: not a fight)
int reorder(uintptr_t l)
{
	uint64_t items = 0;
	int32_t n = 0;
	if (!t7::rd(l, items) || !items || !t7::rd(l + 8, n) || n <= 0 || n > kMaxItems)
		return 0;
	uint8_t *it = reinterpret_cast<uint8_t *>(items);
	if (!t7::safe_copy(g_tmp, uintptr_t(it), size_t(n) * kItem))
		return 0;
	int cls[kMaxItems];
	bool unknown = false;
	for (int i = 0; i < n; ++i)
	{
		uint64_t mw = 0;
		memcpy(&mw, g_tmp + i * kItem + 0x80, 8);
		cls[i] = class_of(mw);
		unknown |= cls[i] < 0;
	}
	if ((unknown && GetTickCount64() - g_cls_at > 500) || GetTickCount64() - g_cls_at > 3000)
	{
		refresh_classes();
		for (int i = 0; i < n; ++i)
		{
			uint64_t mw = 0;
			memcpy(&mw, g_tmp + i * kItem + 0x80, 8);
			cls[i] = class_of(mw);
		}
	}
	int k = 0;
	for (int i = 0; i < n; ++i)
		k += cls[i] == 1;
	if (k == 0)
		return 0;
	int o = 0; // stable: the lifebar HUD in its own order, then the rest in theirs (a permutation of whole items)
	for (int pass = 1; pass >= 0; --pass)
		for (int i = 0; i < n; ++i)
			if ((cls[i] == 1) == (pass == 1))
				memcpy(it + size_t(o++) * kItem, g_tmp + i * kItem, kItem);
	return k;
}
void __fastcall list_hook(uintptr_t r, uintptr_t list, uintptr_t l)
{
	const uintptr_t ret = reinterpret_cast<uintptr_t>(_ReturnAddress()) - t7::exe_base();
	int k = 0;
	if (ret == kListRet && g_on.load(std::memory_order_relaxed) && !g_cover.load(std::memory_order_relaxed) && recent(g_gba_frame) && !g_in_list)
	{
		if ((k = reorder(l)) && g_gba_frame != g_frame)
			++g_n_late[1];
		if (!k)
			++g_n_nohud;
	}
	else if (ret == kListRet && g_on.load(std::memory_order_relaxed) && g_gba_frame && g_frame - g_gba_frame <= 10)
		++g_n_gap;
	if (!k)
		return g_list_orig(r, list, l);
	++g_n_list;
	g_in_list = true;
	uint64_t items = 0;
	int32_t n = 0;
	alignas(8) uint8_t a[0x20], b[0x20]; // the list's header {items, count +8, capacity +0xC, flags +0x10 / +0x11}: two views of the same items
	t7::rd(l, items), t7::rd(l + 8, n);
	if (k < n && t7::safe_copy(a, l, sizeof a))
	{
		memcpy(b, a, sizeof b);
		const int32_t n1 = k, n2 = n - k;
		const uint64_t items2 = items + uint64_t(k) * kItem;
		memcpy(a + 8, &n1, 4), memcpy(a + 0xC, &n1, 4);
		memcpy(b, &items2, 8), memcpy(b + 8, &n2, 4), memcpy(b + 0xC, &n2, 4);
		g_list_orig(r, list, uintptr_t(a));
		append(list);
		uint64_t ctr = 0;
		if (t7::rd(t7::exe_base() + kCounterGlobal, ctr) && ctr)
			--*reinterpret_cast<volatile int32_t *>(uintptr_t(ctr) + 0xD8);
		g_list_orig(r, list, uintptr_t(b));
	}
	else // only the lifebar HUD: the characters after all of it
		g_list_orig(r, list, l), append(list);
	g_in_list = false;
}

// ---- setup (Present = the render thread, every frame: underlay's on_present asks)
bool g_hooked = false, g_hook_failed = false;
void hook(ID3D11DeviceContext *ctx)
{
	if (g_hooked || g_hook_failed || !ctx)
		return;
	const uintptr_t base = t7::exe_base();
	void *lst = reinterpret_cast<void *>(base + kList);
	static const uint8_t lpro[] = { 0x40, 0x57, 0x41, 0x55, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x60 };
	void **vt = *reinterpret_cast<void ***>(ctx);
	g_hooked = coex::cmp(lst, lpro, sizeof lpro) == 0 &&
		MH_CreateHook(lst, reinterpret_cast<void *>(&list_hook), reinterpret_cast<void **>(&g_list_orig)) == MH_OK &&
		MH_CreateHook(vt[33], reinterpret_cast<void *>(&om_hook), reinterpret_cast<void **>(&g_om)) == MH_OK &&
		MH_CreateHook(vt[44], reinterpret_cast<void *>(&vp_hook), reinterpret_cast<void **>(&g_vp)) == MH_OK &&
		MH_EnableHook(lst) == MH_OK && MH_EnableHook(vt[33]) == MH_OK && MH_EnableHook(vt[44]) == MH_OK;
	g_hook_failed = !g_hooked;
	logf("cohud: %s", g_hooked ? "hooked (characters in front of the HUD available)" : "NOT hooked (unexpected code) - the option does nothing");
}
bool want()
{
	++g_frame;
	if (!g_hooked && underlay::g_ctx)
		hook(underlay::g_ctx());
	static ULONGLONG next = 0;
	static bool said = false;
	if (GetTickCount64() >= next) // the log: the first fight frame drawn, and any 10 s with fight frames but nothing drawn
	{
		if (g_n_drawn && !said)
			said = true, logf("cohud: characters drawn in front of the HUD (%d of %d fight frames in the last 10 s)", g_n_drawn, g_n_list);
		else if (g_n_list && !g_n_drawn)
			logf("cohud: %d fight frame(s) in the last 10 s, none drawn (scene copy %s)", g_n_list, g_copy_frame ? "made before" : "never made");
		if (g_n_late[0] || g_n_late[1] || g_n_late[2])
			logf("cohud: in the last 10 s, a Present between the scene and its use: %d copies, %d HUD lists, %d drawings (drawn anyway; %d of %d drawn)",
				g_n_late[0], g_n_late[1], g_n_late[2], g_n_drawn, g_n_list);
		if ((g_n_gap || g_n_nohud) && g_n_list)
			logf("cohud: in the last 10 s of a fight, the HUD drawn the game's way: %d frame(s) without the scene just before, %d without a lifebar movie in "
				"the list (%d of %d drawn)", g_n_gap, g_n_nohud, g_n_drawn, g_n_list);
		g_n_late[0] = g_n_late[1] = g_n_late[2] = 0, g_n_gap = g_n_nohud = 0;
		g_n_list = g_n_drawn = 0, next = GetTickCount64() + 10000;
	}
	return g_hooked && g_on.load(std::memory_order_relaxed);
}

struct Reg { Reg() { underlay::g_co_want = &want, underlay::g_co_scene_end = &scene_end; } } g_reg;

} // namespace cohud
