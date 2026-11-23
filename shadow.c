/*
 * EE2K Renderer stage 3 - sun shadows and ambient occlusion (Direct3D 11 backend).
 *
 * The game lights its units and buildings with one directional "sun" light and paints a round
 * dark blob under each of them. This file replaces the blobs with real shadows:
 *  - while the game draws a frame, every 3D draw that writes depth also writes its view-space
 *    depth into a second render target (G.lz), and every unit, building and tree draw is
 *    recorded as a shadow caster (its converted vertices stay in the ring buffers for the rest
 *    of the frame, because the rings are restarted at the start of every frame)
 *  - when the 3D part of the frame is done (the game switches to its 2D projection for health
 *    bars and the HUD), the casters are drawn again from the sun into a shadow map, and one
 *    pass over the 3D view darkens every pixel the sun cannot see (soft PCF edges); the same
 *    pass adds screen-space ambient occlusion from the depth target
 *  - the game's blob shadows are skipped (KeepBlobShadows=1 keeps them)
 * The game gives terrain and objects different projections (objects get a far plane of 21000
 * so they always win the depth test against the ground), so the pass reconstructs positions
 * from the linear depth target, not from the depth buffer. Terrain arrives already in view
 * space (its view matrix only swaps y and z); objects use a real camera matrix. Both end up
 * in the same view space, which is where all of this works.
 */
#include "d3d11_backend.h"

static const char *g_sh_hlsl =
"struct VI { float4 p : POSITION; float3 n : NORMAL; float4 d : COLOR0; float4 s : COLOR1;\n"
"            float2 t0 : TEXCOORD0; float2 t1 : TEXCOORD1; float2 t2 : TEXCOORD2; float2 t3 : TEXCOORD3; };\n"
"cbuffer SHC : register(b3) { row_major float4x4 wvl; float4 sa; };\n"
"cbuffer SAC : register(b4) { row_major float4x4 lvp; float4 proj, vpr, sun, prm, aop; };\n"
"Texture2D T0 : register(t0); SamplerState S0 : register(s0);\n"
"#if MSAA_N > 1\n"
"Texture2DMS<float, MSAA_N> LZ : register(t1); Texture2DMS<float4, MSAA_N> LN : register(t3);\n"
"#define LZL(p) LZ.Load(int2(p), 0)\n"
"#define LNL(p) LN.Load(int2(p), 0)\n"
"#else\n"
"Texture2D<float> LZ : register(t1); Texture2D<float4> LN : register(t3);\n"
"#define LZL(p) LZ.Load(int3(p, 0))\n"
"#define LNL(p) LN.Load(int3(p, 0))\n"
"#endif\n"
"Texture2D<float> SM : register(t2);\n"
"Texture2D<float> AO : register(t4);\n"
"SamplerComparisonState SC : register(s1);\n"
"struct SO { float4 p : SV_Position; float2 t : TEXCOORD0; };\n"
"SO vs_smap(VI i) { SO o; o.p = mul(float4(i.p.xyz, 1), wvl); o.t = i.t0; return o; }\n"
"void ps_smap(SO i) { if (T0.Sample(S0, i.t).a < sa.x) discard; }\n"
/* view-space position of a pixel centre p with linear depth z */
"float3 vpos(float2 p, float z) {\n"
"  float2 n = float2((p.x - vpr.x) / vpr.z * 2 - 1, 1 - (p.y - vpr.y) / vpr.w * 2);\n"
"  return float3((n.x - proj.z) * z / proj.x, (n.y - proj.w) * z / proj.y, z);\n"
"}\n"
"float zat(int2 p) { return abs(LZL(p)); }\n"
/* lz > 0: ground (unlit, already in view space), lz < 0: a lit object (unit, building, tree) */
"float4 ps_apply(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {\n"
"  int2 ip = int2(pos.xy);\n"
"  float zs = LZL(ip);\n"
"  if (zs == 0) discard;\n"
"  bool obj = zs < 0;\n"
"  float z = abs(zs);\n"
"  float3 P = vpos(pos.xy, z);\n"
"  float4 nc = LNL(ip);\n"
"  float3 N = nc.xyz;\n"
"  float nn = dot(N, N);\n"
"  N = nn > 0.01 ? N * rsqrt(nn) : normalize(-P);\n"
"  float f = 1;\n"
"  if (prm.w > 0) {\n"
"    float ndl = dot(N, sun.xyz), k = saturate(ndl * 4);\n"
"    if (k > 0) {\n"
"      float4 L = mul(float4(P + N * (prm.y * (1.5 - ndl)), 1), lvp);\n"
"      float2 t = float2(L.x * 0.5 + 0.5, 0.5 - L.y * 0.5);\n"
"      float ref = L.z - prm.z, vis = 0;\n"
"      [unroll] for (int j = 0; j < 4; j++)\n"
"        [unroll] for (int i = 0; i < 4; i++)\n"
"          vis += SM.SampleCmpLevelZero(SC, t + (float2(i, j) - 1.5) * prm.x, ref);\n"
"      f = 1 - sun.w * (1 - vis * (1.0 / 16)) * k;\n"
"    }\n"
"  }\n"
/* ground pixels: the ambient occlusion of the 4x4 block around this pixel (the AO pass rotates its
   samples in a 4x4 pattern, so this average removes the pattern), only over pixels at about the
   same depth so it does not bleed across edges */
"  if (aop.x > 0 && !obj) {\n"
"    float ao = 0, wsum = 0;\n"
"    [unroll] for (int by = -2; by < 2; by++)\n"
"      [unroll] for (int bx = -2; bx < 2; bx++) {\n"
"        int2 p2 = ip + int2(bx, by);\n"
"        float z2 = LZL(p2);\n"
"        float w = z2 > 0 && abs(z2 - z) < z * 0.03 ? 1 : 0;\n"
"        ao += AO.Load(int3(p2, 0)) * w; wsum += w;\n"
"      }\n"
"    f *= 1 - aop.y * ao / max(wsum, 1);\n"
"  }\n"
"  f = lerp(f, 1, saturate(nc.w));\n"   /* drawn over by an icon, effect or mark without depth */
"  return float4(f, f, f, 1);\n"
"}\n"
/* ambient occlusion of a ground pixel: only units, buildings and trees occlude (lz < 0) - the
   ground's own bumps are already in its baked lighting */
"float ps_ao(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {\n"
"  int2 ip = int2(pos.xy);\n"
"  float z = LZL(ip);\n"
"  if (z <= 0) return 0;\n"
"  float3 P = vpos(pos.xy, z);\n"
"  float3 N = LNL(ip).xyz;\n"
"  float nn = dot(N, N);\n"
"  N = nn > 0.01 ? N * rsqrt(nn) : normalize(-P);\n"
"  float3 T = normalize(cross(N, abs(N.y) < 0.9 ? float3(0, 1, 0) : float3(1, 0, 0))), B = cross(N, T);\n"
"  static const float bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };\n"
"  float a0 = (bayer[(ip.x & 3) + (ip.y & 3) * 4] + 0.5) * (6.2831853 / 16);\n"
"  float occ = 0;\n"
"  [unroll] for (int s = 0; s < 12; s++) {\n"
"    float a = a0 + s * 2.3999632, r = aop.z * (0.25 + 0.75 * (s + 0.5) / 12);\n"
"    float3 q = P + (T * cos(a) + B * sin(a)) * r + N * (r * 0.5);\n"
"    if (q.z <= 0.1) continue;\n"
"    float2 n = float2(q.x * proj.x / q.z + proj.z, q.y * proj.y / q.z + proj.w);\n"
"    float zo = LZL(int2(vpr.x + (n.x + 1) * 0.5 * vpr.z, vpr.y + (1 - n.y) * 0.5 * vpr.w));\n"
"    if (zo < 0) { zo = -zo; if (zo < q.z - 0.05) occ += saturate(aop.z / max(z - zo, 1e-3)) * saturate((q.z - zo) * 3); }\n"
"  }\n"
"  return saturate(occ * (1.0 / 12) * 1.6);\n"
"}\n";

ID3DBlob *ee_compile(const char *src, const char *entry, const char *target);
extern unsigned g_ring_gen;

typedef struct { float wvl[16]; float sa[4]; } SHC;
typedef struct { float lvp[16]; float proj[4], vpr[4], sun[4], prm[4], aop[4]; } SAC;

typedef struct {
    float wv[16];
    int base, nv, io, nidx;
    D3D11_PRIMITIVE_TOPOLOGY topo;
    ID3D11ShaderResourceView *srv;
    float aref;
    unsigned gen;
} Caster;

static int s_ok = -1;                        /* -1 not tried, 0 unavailable, 1 ready */
static ID3D11VertexShader *s_vs;
static ID3D11PixelShader *s_ps, *s_ps_apply, *s_ps_ao;
static ID3D11Texture2D *s_aot;               /* ambient occlusion of the ground, before the 4x4 average */
static ID3D11RenderTargetView *s_ao_rtv;
static ID3D11ShaderResourceView *s_ao_srv;
static ID3D11Buffer *s_cb, *s_acb;
static ID3D11Texture2D *s_map;
static ID3D11DepthStencilView *s_dsv;
static ID3D11ShaderResourceView *s_srv;
static int s_map_size;
static ID3D11RasterizerState *s_rs;
static ID3D11DepthStencilState *s_dss;
static ID3D11SamplerState *s_cmp;
static ID3D11BlendState *s_bs_mul;

static Caster *s_cast;
static int s_ncast, s_capc, s_late;
static int s_pending, s_resolved;
static float s_rmin[3], s_rmax[3];
static int s_nrecv;
static float s_basis[9];                     /* light axes r, u, f of the last shadow pass (view space) */
static int s_basis_ok;
static float s_lmin[3], s_lmax[3];           /* light-space bounds of everything drawn inside the view */
static int s_lpts;
static float s_proj[4];                      /* _11 _22 _31 _32 of the 3D projection */
static D3DVIEWPORT7 s_vp;
static float s_sun[3];                       /* world direction the sunlight travels */
static int s_have_sun;
static D3DMATRIX s_vcam;
static int s_have_cam;
static double s_tm;
static long s_frames, s_casts;

/* ------------------------------------------------------------------ resources */
static int s_built_for = -1;                 /* sample count the pass shaders were compiled for */
static int init_shaders(void)
{
    if (s_ok >= 0 && s_built_for == g_msaa) return s_ok;
    if (s_ok >= 0) {                          /* the sample count changed (a new game resolution) */
        SAFE_RELEASE(s_vs); SAFE_RELEASE(s_ps); SAFE_RELEASE(s_ps_apply); SAFE_RELEASE(s_ps_ao);
        SAFE_RELEASE(s_cb); SAFE_RELEASE(s_acb); SAFE_RELEASE(s_rs); SAFE_RELEASE(s_dss); SAFE_RELEASE(s_cmp); SAFE_RELEASE(s_bs_mul);
    }
    s_ok = 0;
    s_built_for = g_msaa;
    static char src[16384];
    snprintf(src, sizeof src, "#define MSAA_N %d\n%s", g_msaa > 1 ? g_msaa : 1, g_sh_hlsl);
    ID3DBlob *vs = ee_compile(src, "vs_smap", "vs_4_0"), *ps = ee_compile(src, "ps_smap", "ps_4_0");
    ID3DBlob *pa = ee_compile(src, "ps_apply", "ps_4_0"), *po = ee_compile(src, "ps_ao", "ps_4_0");
    int ok = vs && ps && pa && po &&
        SUCCEEDED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(po), ID3D10Blob_GetBufferSize(po), NULL, &s_ps_ao)) &&
        SUCCEEDED(ID3D11Device_CreateVertexShader(G.dev, ID3D10Blob_GetBufferPointer(vs), ID3D10Blob_GetBufferSize(vs), NULL, &s_vs)) &&
        SUCCEEDED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(ps), ID3D10Blob_GetBufferSize(ps), NULL, &s_ps)) &&
        SUCCEEDED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(pa), ID3D10Blob_GetBufferSize(pa), NULL, &s_ps_apply));
    SAFE_RELEASE(vs); SAFE_RELEASE(ps); SAFE_RELEASE(pa); SAFE_RELEASE(po);
    if (!ok) { ee_log("shadow shaders unavailable: shadows off"); return 0; }
    D3D11_BUFFER_DESC bd = { sizeof(SHC), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    ID3D11Device_CreateBuffer(G.dev, &bd, NULL, &s_cb);
    bd.ByteWidth = sizeof(SAC);
    ID3D11Device_CreateBuffer(G.dev, &bd, NULL, &s_acb);
    D3D11_RASTERIZER_DESC rd;
    memset(&rd, 0, sizeof rd);
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthBias = 400;
    rd.SlopeScaledDepthBias = 1.5f;
    rd.DepthClipEnable = FALSE;               /* casters nearer the sun than the box clamp to 0 */
    ID3D11Device_CreateRasterizerState(G.dev, &rd, &s_rs);
    D3D11_DEPTH_STENCIL_DESC ds;
    memset(&ds, 0, sizeof ds);
    ds.DepthEnable = TRUE;
    ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    ds.DepthFunc = D3D11_COMPARISON_LESS;
    ID3D11Device_CreateDepthStencilState(G.dev, &ds, &s_dss);
    D3D11_SAMPLER_DESC sd;
    memset(&sd, 0, sizeof sd);
    sd.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
    sd.BorderColor[0] = sd.BorderColor[1] = sd.BorderColor[2] = sd.BorderColor[3] = 1.0f;
    sd.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    ID3D11Device_CreateSamplerState(G.dev, &sd, &s_cmp);
    D3D11_BLEND_DESC b;
    memset(&b, 0, sizeof b);
    b.RenderTarget[0].BlendEnable = TRUE;
    b.RenderTarget[0].SrcBlend = D3D11_BLEND_ZERO;
    b.RenderTarget[0].DestBlend = D3D11_BLEND_SRC_COLOR;
    b.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    b.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
    b.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    b.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    b.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    ID3D11Device_CreateBlendState(G.dev, &b, &s_bs_mul);
    if (!s_cb || !s_acb || !s_rs || !s_dss || !s_cmp || !s_bs_mul) { ee_log("shadow states unavailable: shadows off"); return 0; }
    s_ok = 1;
    return 1;
}

static int ensure_map(void)
{
    int n = cfg.shadow_map;
    if (s_map && s_map_size == n) return 1;
    SAFE_RELEASE(s_srv); SAFE_RELEASE(s_dsv); SAFE_RELEASE(s_map);
    D3D11_TEXTURE2D_DESC td = { (UINT)n, (UINT)n, 1, 1, DXGI_FORMAT_R32_TYPELESS, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    D3D11_DEPTH_STENCIL_VIEW_DESC dv;
    memset(&dv, 0, sizeof dv);
    dv.Format = DXGI_FORMAT_D32_FLOAT;
    dv.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    D3D11_SHADER_RESOURCE_VIEW_DESC sv;
    memset(&sv, 0, sizeof sv);
    sv.Format = DXGI_FORMAT_R32_FLOAT;
    sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    sv.Texture2D.MipLevels = 1;
    if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &s_map)) ||
        FAILED(ID3D11Device_CreateDepthStencilView(G.dev, (ID3D11Resource *)s_map, &dv, &s_dsv)) ||
        FAILED(ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)s_map, &sv, &s_srv))) {
        ee_log("shadow map %dx%d failed: shadows off", n, n);
        SAFE_RELEASE(s_srv); SAFE_RELEASE(s_dsv); SAFE_RELEASE(s_map);
        return 0;
    }
    s_map_size = n;
    ee_log("shadow map %dx%d", n, n);
    return 1;
}

void shadow_release(void)
{
    SAFE_RELEASE(G.lz_srv); SAFE_RELEASE(G.lz_rtv); SAFE_RELEASE(G.lz);
    SAFE_RELEASE(G.ln_srv); SAFE_RELEASE(G.ln_rtv); SAFE_RELEASE(G.ln);
    SAFE_RELEASE(G.lw_srv); SAFE_RELEASE(G.lw_rtv); SAFE_RELEASE(G.lw);
    SAFE_RELEASE(s_ao_srv); SAFE_RELEASE(s_ao_rtv); SAFE_RELEASE(s_aot);
}

void shadow_set_mode(int w, int h)
{
    shadow_release();
    if (!cfg.shadows && !cfg.ao && !post_enabled()) return;
    if (G.fl < D3D_FEATURE_LEVEL_10_1) {       /* needs a different blend per render target */
        static int said;
        if (!said++) ee_log("shadows and ambient occlusion need a Direct3D 10.1 graphics card: off");
        return;
    }
    if (!init_shaders() && !post_enabled()) return;
    D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_R32_FLOAT, { (UINT)(g_msaa > 1 ? g_msaa : 1), 0 }, D3D11_USAGE_DEFAULT,
                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    D3D11_TEXTURE2D_DESC tn = td;
    tn.Format = DXGI_FORMAT_R8G8B8A8_SNORM;
    if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &G.lz)) ||
        FAILED(ID3D11Device_CreateRenderTargetView(G.dev, (ID3D11Resource *)G.lz, NULL, &G.lz_rtv)) ||
        FAILED(ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)G.lz, NULL, &G.lz_srv)) ||
        FAILED(ID3D11Device_CreateTexture2D(G.dev, &tn, NULL, &G.ln)) ||
        FAILED(ID3D11Device_CreateRenderTargetView(G.dev, (ID3D11Resource *)G.ln, NULL, &G.ln_rtv)) ||
        FAILED(ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)G.ln, NULL, &G.ln_srv))) {
        ee_log("depth target %dx%d failed: shadows off", w, h);
        shadow_release();
        return;
    }
    float zero[4] = { 0 };
    ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.lz_rtv, zero);
    ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.ln_rtv, zero);
    if (post_enabled() && cfg.water) {             /* stage 6: the water surface's depth */
        D3D11_TEXTURE2D_DESC tw = td;
        tw.Format = DXGI_FORMAT_R16G16_FLOAT;            /* depth, opacity */
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &tw, NULL, &G.lw)) ||
            FAILED(ID3D11Device_CreateRenderTargetView(G.dev, (ID3D11Resource *)G.lw, NULL, &G.lw_rtv)) ||
            FAILED(ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)G.lw, NULL, &G.lw_srv))) {
            ee_log("water target failed: better water off");
            SAFE_RELEASE(G.lw_srv); SAFE_RELEASE(G.lw_rtv); SAFE_RELEASE(G.lw);
        } else ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.lw_rtv, zero);
    }
    if (cfg.ao) {
        D3D11_TEXTURE2D_DESC ta = td;
        ta.Format = DXGI_FORMAT_R8_UNORM;
        ta.SampleDesc.Count = 1;
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &ta, NULL, &s_aot)) ||
            FAILED(ID3D11Device_CreateRenderTargetView(G.dev, (ID3D11Resource *)s_aot, NULL, &s_ao_rtv)) ||
            FAILED(ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)s_aot, NULL, &s_ao_srv))) {
            ee_log("ambient occlusion target failed: ambient occlusion off");
            SAFE_RELEASE(s_ao_srv); SAFE_RELEASE(s_ao_rtv); SAFE_RELEASE(s_aot);
        } else ID3D11DeviceContext_ClearRenderTargetView(G.ctx, s_ao_rtv, zero);
    }
}

/* the game cleared depth: the linear depth target follows (0 = nothing 3D here) */
void shadow_lz_clear(const RECT *r)
{
    if (!G.lz_rtv) return;
    float zero[4] = { 0 };
    if (!r || (r->left <= 0 && r->top <= 0 && r->right >= G.rt_w && r->bottom >= G.rt_h)) {
        ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.lz_rtv, zero);
        ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.ln_rtv, zero);
        if (G.lw_rtv) ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.lw_rtv, zero);
        return;
    }
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &G.lz_rtv, NULL);
    quad_draw(NULL, r, NULL, 1, 1, 0, G.rt_w, G.rt_h, zero);
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &G.ln_rtv, NULL);
    quad_draw(NULL, r, NULL, 1, 1, 0, G.rt_w, G.rt_h, zero);
    if (G.lw_rtv) {
        ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &G.lw_rtv, NULL);
        quad_draw(NULL, r, NULL, 1, 1, 0, G.rt_w, G.rt_h, zero);
    }
    device_invalidate_rt();
}

/* ------------------------------------------------------------------ recording during the frame */
/* light-space bounds of the vertices that are inside the view (with last pass's light axes: the
   camera never rotates, so they stay valid; a vertex outside the view does not widen the box) */
static void add_points(const BYTE *v, int stride, int nv, const D3DMATRIX *wv, const D3DMATRIX *proj)
{
    if (!s_basis_ok) return;
    const float *m = &wv->_11, *r = s_basis, *u = s_basis + 3, *f = s_basis + 6;
    float p11 = proj->_11, p22 = proj->_22, p31 = proj->_31, p32 = proj->_32;
    for (int i = 0; i < nv; i++, v += stride) {
        const float *p = (const float *)v;
        float x = p[0] * m[0] + p[1] * m[4] + p[2] * m[8] + m[12];
        float y = p[0] * m[1] + p[1] * m[5] + p[2] * m[9] + m[13];
        float z = p[0] * m[2] + p[1] * m[6] + p[2] * m[10] + m[14];
        if (z < 0.5f) continue;
        float lim = z * 1.05f;
        if (fabsf(x * p11 + z * p31) > lim || fabsf(y * p22 + z * p32) > lim) continue;
        float q[3] = { x * r[0] + y * r[1] + z * r[2], x * u[0] + y * u[1] + z * u[2], x * f[0] + y * f[1] + z * f[2] };
        if (!s_lpts++) { memcpy(s_lmin, q, 12); memcpy(s_lmax, q, 12); continue; }
        for (int k = 0; k < 3; k++) { if (q[k] < s_lmin[k]) s_lmin[k] = q[k]; if (q[k] > s_lmax[k]) s_lmax[k] = q[k]; }
    }
}

void shadow_caster(const BYTE *v, int stride, const D3DMATRIX *wv, const D3DMATRIX *proj, int base, int nv, int io, int nidx,
                   D3D11_PRIMITIVE_TOPOLOGY topo, ID3D11ShaderResourceView *srv, float aref)
{
    if (s_resolved) { s_late++; return; }
    {   /* the object's origin is enough here (it stands on the ground that is already counted);
           every vertex of a large army would cost real CPU time */
        float o[3] = { 0, 0, 0 };
        (void)v; (void)stride;
        add_points((const BYTE *)o, 0, 1, wv, proj);
    }
    if (s_ncast == s_capc) {
        int nc = s_capc ? s_capc * 2 : 512;
        Caster *n = realloc(s_cast, (size_t)nc * sizeof *n);
        if (!n) return;
        s_cast = n; s_capc = nc;
    }
    Caster *c = &s_cast[s_ncast++];
    memcpy(c->wv, &wv->_11, 64);
    c->base = base; c->nv = nv; c->io = io; c->nidx = nidx; c->topo = topo;
    c->srv = srv; c->aref = aref; c->gen = g_ring_gen;
    s_pending = 1;
}

void shadow_receiver(const BYTE *v, int stride, int nv, const D3DMATRIX *wv, const D3DMATRIX *proj, const D3DVIEWPORT7 *vp)
{
    if (s_resolved) return;
    const float *m = &wv->_11;
    for (int i = 0; i < nv; i++, v += stride) {
        const float *p = (const float *)v;
        float q[3] = { p[0] * m[0] + p[1] * m[4] + p[2] * m[8] + m[12],
                       p[0] * m[1] + p[1] * m[5] + p[2] * m[9] + m[13],
                       p[0] * m[2] + p[1] * m[6] + p[2] * m[10] + m[14] };
        if (!s_nrecv && !i) { memcpy(s_rmin, q, 12); memcpy(s_rmax, q, 12); }
        for (int k = 0; k < 3; k++) { if (q[k] < s_rmin[k]) s_rmin[k] = q[k]; if (q[k] > s_rmax[k]) s_rmax[k] = q[k]; }
    }
    s_nrecv += nv;
    add_points(v - (size_t)nv * stride, stride, nv, wv, proj);
    s_proj[0] = proj->_11; s_proj[1] = proj->_22; s_proj[2] = proj->_31; s_proj[3] = proj->_32;
    s_vp = *vp;
    s_pending = 1;
}

/* a lit draw: its directional light is the game's sun, its view matrix is the real camera */
void shadow_sun(const float dir[3], const D3DMATRIX *view)
{
    if (!cfg.sun_fixed) {
        float h = sqrtf(dir[0] * dir[0] + dir[1] * dir[1]), l = sqrtf(h * h + dir[2] * dir[2]);
        /* the game lights trees from straight above: only a slanted light is the sun */
        if (l > 1e-6f && h / l > 0.25f && dir[2] < 0) {
            s_sun[0] = dir[0] / l; s_sun[1] = dir[1] / l; s_sun[2] = dir[2] / l;
            s_have_sun = 1;
        }
    }
    s_vcam = *view;
    s_have_cam = 1;
}

int shadow_pending(void) { return s_pending && !s_resolved; }
int g_shadow_bypass;                         /* debug A/B: 1 original, 2 shadows only, 3 ambient occlusion only */

/* ------------------------------------------------------------------ the passes */
static void cross3(const float *a, const float *b, float *o)
{
    o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0];
}
static void norm3(float *a)
{
    float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    if (l > 1e-12f) { a[0] /= l; a[1] /= l; a[2] /= l; }
}
static float dot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

static void mul44(const float *A, const float *B, float *R)
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            R[i * 4 + j] = A[i * 4] * B[j] + A[i * 4 + 1] * B[4 + j] + A[i * 4 + 2] * B[8 + j] + A[i * 4 + 3] * B[12 + j];
}

static void resolve(void)
{
    if (!s_ok || !G.lz_srv || !s_nrecv) return;
    int do_shadow = cfg.shadows && s_ncast > 0 && s_have_cam && (s_have_sun || cfg.sun_fixed) && g_shadow_bypass != 3;
    int do_ao = cfg.ao && cfg.ao_strength > 0 && s_ao_rtv && g_shadow_bypass != 2;
    if (do_shadow && !ensure_map()) do_shadow = 0;
    if (!do_shadow && !do_ao) return;
    double t0 = cfg.debug ? ee_now() : 0;
    ID3D11DeviceContext *x = G.ctx;
    const float *V = &s_vcam._11;
    SAC a;
    memset(&a, 0, sizeof a);
    if (do_shadow) {
        /* the sun's travel direction in view space */
        float sw[3];
        if (cfg.sun_fixed) {
            float az = cfg.sun_az * 3.14159265f / 180, el = cfg.sun_el * 3.14159265f / 180;
            sw[0] = -cosf(el) * sinf(az); sw[1] = -cosf(el) * cosf(az); sw[2] = -sinf(el);
        } else {
            /* the game's sun, but never lower than MinSunHeight: some scenarios light units from 27
               degrees, which would stretch every shadow to twice the unit's height */
            memcpy(sw, s_sun, 12);
            float hl = sqrtf(sw[0] * sw[0] + sw[1] * sw[1]), mn = cfg.sun_min_el * 3.14159265f / 180;
            if (hl > 1e-6f && atan2f(-sw[2], hl) < mn) {
                sw[0] = sw[0] / hl * cosf(mn); sw[1] = sw[1] / hl * cosf(mn); sw[2] = -sinf(mn);
            }
        }
        float f[3] = { sw[0] * V[0] + sw[1] * V[4] + sw[2] * V[8], sw[0] * V[1] + sw[1] * V[5] + sw[2] * V[9],
                       sw[0] * V[2] + sw[1] * V[6] + sw[2] * V[10] };
        norm3(f);
        float upr[3] = { 0, 1, 0 };
        if (fabsf(f[1]) > 0.95f) { upr[1] = 0; upr[2] = 1; }
        float r[3], u[3];
        cross3(upr, f, r); norm3(r);
        cross3(f, r, u);
        /* light-space box around everything drawn inside the view */
        float bmin[3], bmax[3];
        int same = s_basis_ok && dot3(f, s_basis + 6) > 0.99999f && dot3(r, s_basis) > 0.99999f;
        if (same && s_lpts > 0) {
            for (int k = 0; k < 3; k++) { bmin[k] = s_lmin[k]; bmax[k] = s_lmax[k]; }
            for (int k = 0; k < 2; k++) { bmin[k] -= 1.5f; bmax[k] += 1.5f; }   /* terrain triangles crossing the edges */
        } else {
            /* first frame (or the sun moved): the receivers' box, clipped to the view frustum */
            float fmin[3] = { 1e30f, 1e30f, 1e30f }, fmax[3] = { -1e30f, -1e30f, -1e30f };
            for (int k = 0; k < 3; k++) { bmin[k] = 1e30f; bmax[k] = -1e30f; }
            for (int c = 0; c < 8; c++) {
                float p[3] = { c & 1 ? s_rmax[0] : s_rmin[0], c & 2 ? s_rmax[1] : s_rmin[1], c & 4 ? s_rmax[2] : s_rmin[2] };
                float q[3] = { dot3(p, r), dot3(p, u), dot3(p, f) };
                for (int k = 0; k < 3; k++) { if (q[k] < bmin[k]) bmin[k] = q[k]; if (q[k] > bmax[k]) bmax[k] = q[k]; }
                float z = c & 4 ? s_rmax[2] : s_rmin[2];
                if (z < 1.0f) z = 1.0f;
                float nx = c & 1 ? 1.0f : -1.0f, ny = c & 2 ? 1.0f : -1.0f;
                float pf[3] = { (nx - s_proj[2]) * z / s_proj[0], (ny - s_proj[3]) * z / s_proj[1], z };
                float qf[3] = { dot3(pf, r), dot3(pf, u), dot3(pf, f) };
                for (int k = 0; k < 3; k++) { if (qf[k] < fmin[k]) fmin[k] = qf[k]; if (qf[k] > fmax[k]) fmax[k] = qf[k]; }
            }
            for (int k = 0; k < 2; k++) {
                if (fmin[k] > bmin[k]) bmin[k] = fmin[k];
                if (fmax[k] < bmax[k]) bmax[k] = fmax[k];
            }
        }
        memcpy(s_basis, r, 12); memcpy(s_basis + 3, u, 12); memcpy(s_basis + 6, f, 12);
        s_basis_ok = 1;
        /* sizes in steps of 2 units and a box origin on a texel grid fixed to the world, so the
           shadow texels stay put while the camera scrolls (no crawling edges) */
        float ex = ceilf((bmax[0] - bmin[0]) / 2) * 2 + 2, ey = ceilf((bmax[1] - bmin[1]) / 2) * 2 + 2;
        if (ex < 4) ex = 4;
        if (ey < 4) ey = 4;
        float tx = ex / (float)s_map_size, ty = ey / (float)s_map_size;
        float texel = tx > ty ? tx : ty;
        const float t[3] = { V[12], V[13], V[14] };
        float o0 = dot3(t, r), o1 = dot3(t, u);
        float cx = (bmin[0] + bmax[0]) * 0.5f, cy = (bmin[1] + bmax[1]) * 0.5f;
        cx = o0 + floorf((cx - o0) / tx + 0.5f) * tx;
        cy = o1 + floorf((cy - o1) / ty + 0.5f) * ty;
        float z0 = bmin[2] - 40.0f, z1 = bmax[2] + 2.0f, zr = z1 - z0, hx = ex * 0.5f, hy = ey * 0.5f;
        float M[16] = { r[0] / hx, u[0] / hy, f[0] / zr, 0,
                        r[1] / hx, u[1] / hy, f[1] / zr, 0,
                        r[2] / hx, u[2] / hy, f[2] / zr, 0,
                        -cx / hx, -cy / hy, -z0 / zr, 1 };
        /* 1) the casters into the shadow map */
        ID3D11DeviceContext_OMSetRenderTargets(x, 0, NULL, s_dsv);
        ID3D11DeviceContext_ClearDepthStencilView(x, s_dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
        D3D11_VIEWPORT vp = { 0, 0, (float)s_map_size, (float)s_map_size, 0, 1 };
        ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
        ID3D11DeviceContext_RSSetState(x, s_rs);
        ID3D11DeviceContext_OMSetDepthStencilState(x, s_dss, 0);
        float bf[4] = { 0 };
        ID3D11DeviceContext_OMSetBlendState(x, G.bs_opaque, bf, 0xffffffffu);
        ID3D11DeviceContext_IASetInputLayout(x, G.il);
        UINT stride = sizeof(CVert), off = 0;
        ID3D11DeviceContext_IASetVertexBuffers(x, 0, 1, &G.ring_vb, &stride, &off);
        ID3D11DeviceContext_IASetIndexBuffer(x, G.ring_ib, DXGI_FORMAT_R16_UINT, 0);
        ID3D11DeviceContext_VSSetShader(x, s_vs, NULL, 0);
        ID3D11DeviceContext_VSSetConstantBuffers(x, 3, 1, &s_cb);
        ID3D11DeviceContext_PSSetConstantBuffers(x, 3, 1, &s_cb);
        ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &G.smp_point);
        D3D11_PRIMITIVE_TOPOLOGY cur = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
        int drawn = 0;
        for (int i = 0; i < s_ncast; i++) {
            Caster *c = &s_cast[i];
            if (c->gen != g_ring_gen) continue;          /* the ring wrapped within this frame */
            SHC sc;
            mul44(c->wv, M, sc.wvl);
            sc.sa[0] = c->aref; sc.sa[1] = sc.sa[2] = sc.sa[3] = 0;
            ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)s_cb, 0, NULL, &sc, 0, 0);
            int alpha = c->srv && c->aref > 0;
            ID3D11DeviceContext_PSSetShader(x, alpha ? s_ps : NULL, NULL, 0);
            if (alpha) ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &c->srv);
            if (c->topo != cur) { ID3D11DeviceContext_IASetPrimitiveTopology(x, c->topo); cur = c->topo; }
            if (c->nidx) ID3D11DeviceContext_DrawIndexed(x, (UINT)c->nidx, (UINT)(c->io / 2), c->base);
            else ID3D11DeviceContext_Draw(x, (UINT)c->nv, (UINT)c->base);
            drawn++;
        }
        s_casts += drawn;
        /* view space -> shadow map */
        memcpy(a.lvp, M, 64);
        a.sun[0] = -f[0]; a.sun[1] = -f[1]; a.sun[2] = -f[2]; a.sun[3] = cfg.shadow_strength;
        float spacing = cfg.shadow_soft <= 0 ? 0.35f : (cfg.shadow_soft == 1 ? 1.0f : 2.0f);
        a.prm[0] = spacing / (float)s_map_size;
        a.prm[1] = texel * 1.5f;
        a.prm[2] = 0.03f / zr;
        a.prm[3] = 1;
    }
    a.proj[0] = s_proj[0]; a.proj[1] = s_proj[1]; a.proj[2] = s_proj[2]; a.proj[3] = s_proj[3];
    a.vpr[0] = (float)s_vp.dwX; a.vpr[1] = (float)s_vp.dwY;
    a.vpr[2] = s_vp.dwWidth ? (float)s_vp.dwWidth : (float)G.rt_w;
    a.vpr[3] = s_vp.dwHeight ? (float)s_vp.dwHeight : (float)G.rt_h;
    a.aop[0] = do_ao ? 1.0f : 0.0f;
    a.aop[1] = cfg.ao_strength;               /* on the ground: contact shadows around everything standing on it */
    a.aop[2] = 1.0f;                          /* radius in world units (a citizen is about 1 tall) */
    a.aop[3] = 0.0f;                          /* objects: their textures already carry their own shading */
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)s_acb, 0, NULL, &a, 0, 0);
    /* 2) ambient occlusion of the ground, then 3) darken the 3D view */
    RECT rc = { (LONG)a.vpr[0], (LONG)a.vpr[1], (LONG)(a.vpr[0] + a.vpr[2]), (LONG)(a.vpr[1] + a.vpr[3]) };
    struct { float dst[4], src[4], col[4]; int mode[4]; } q;
    memset(&q, 0, sizeof q);
    q.dst[0] = rc.left * 2.0f / G.rt_w - 1; q.dst[1] = 1 - rc.top * 2.0f / G.rt_h;
    q.dst[2] = rc.right * 2.0f / G.rt_w - 1; q.dst[3] = 1 - rc.bottom * 2.0f / G.rt_h;
    q.src[2] = q.src[3] = 1;
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)G.qcb, 0, NULL, &q, 0, 0);
    ID3D11DeviceContext_IASetInputLayout(x, NULL);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D11DeviceContext_VSSetShader(x, G.vs_quad, NULL, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(x, 2, 1, &G.qcb);
    ID3D11DeviceContext_PSSetConstantBuffers(x, 4, 1, &s_acb);
    ID3D11DeviceContext_PSSetSamplers(x, 1, 1, &s_cmp);
    ID3D11DeviceContext_OMSetDepthStencilState(x, G.dss_off, 0);
    ID3D11DeviceContext_RSSetState(x, G.rs_plain);
    D3D11_VIEWPORT fv = { 0, 0, (float)G.rt_w, (float)G.rt_h, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(x, 1, &fv);
    float bf2[4] = { 0 };
    if (do_ao) {
        ID3D11DeviceContext_OMSetRenderTargets(x, 1, &s_ao_rtv, NULL);
        ID3D11ShaderResourceView *sa[4] = { NULL, G.lz_srv, NULL, G.ln_srv };
        ID3D11DeviceContext_PSSetShaderResources(x, 0, 4, sa);
        ID3D11DeviceContext_PSSetShader(x, s_ps_ao, NULL, 0);
        ID3D11DeviceContext_OMSetBlendState(x, G.bs_opaque, bf2, 0xffffffffu);
        ID3D11DeviceContext_Draw(x, 4, 0);
    }
    ID3D11RenderTargetView *crtv = active_rtv();
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &crtv, NULL);
    ID3D11ShaderResourceView *srv[5] = { NULL, G.lz_srv, do_shadow ? s_srv : NULL, G.ln_srv, do_ao ? s_ao_srv : NULL };
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 5, srv);
    ID3D11DeviceContext_PSSetShader(x, s_ps_apply, NULL, 0);
    ID3D11DeviceContext_OMSetBlendState(x, s_bs_mul, bf2, 0xffffffffu);
    ID3D11DeviceContext_Draw(x, 4, 0);
    ID3D11ShaderResourceView *none[5] = { NULL, NULL, NULL, NULL, NULL };
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 5, none);
    device_invalidate_rt();
    if (dump_frame_active() && !g_msaa) {
        dump_texture(G.lz, "dump_lz.bmp", 1);
        dump_texture(G.ln, "dump_ln.bmp", 2);
        if (do_shadow) dump_texture(s_map, "dump_smap.bmp", 1);
        ee_log("shadow box: recv %d verts view min %.1f %.1f %.1f max %.1f %.1f %.1f, %d casters, sun view %.3f %.3f %.3f, "
               "prm %.5f %.4f %.5f, proj %.3f %.3f vp %.0f %.0f %.0f %.0f",
               s_nrecv, s_rmin[0], s_rmin[1], s_rmin[2], s_rmax[0], s_rmax[1], s_rmax[2], s_ncast, a.sun[0], a.sun[1], a.sun[2],
               a.prm[0], a.prm[1], a.prm[2], a.proj[0], a.proj[1], a.vpr[0], a.vpr[1], a.vpr[2], a.vpr[3]);
        const float *L = a.lvp;
        ee_log("light matrix %.4f %.4f %.4f / %.4f %.4f %.4f / %.4f %.4f %.4f / %.3f %.3f %.3f", L[0], L[1], L[2], L[4], L[5], L[6],
               L[8], L[9], L[10], L[12], L[13], L[14]);
    }
    if (cfg.debug) s_tm += ee_now() - t0;
    s_frames++;
}

/* the 3D part of the frame is over (2D projection, EndScene, a blit or a lock of the back buffer) */
void shadow_flush_3d(void)
{
    if (!shadow_pending()) return;
    if (g_shadow_bypass != 1) resolve();
    s_resolved = 1;
    if (g_shadow_bypass != 1) post_apply();      /* stage 6: the look of the 3D world */
}

/* stage 6: the direction towards the sun in view space (0 = no sun known yet) */
int shadow_sun_view(float out[3])
{
    if (!s_have_cam || (!s_have_sun && !cfg.sun_fixed)) return 0;
    float sw[3];
    if (cfg.sun_fixed) {
        float az = cfg.sun_az * 3.14159265f / 180, el = cfg.sun_el * 3.14159265f / 180;
        sw[0] = -cosf(el) * sinf(az); sw[1] = -cosf(el) * cosf(az); sw[2] = -sinf(el);
    } else memcpy(sw, s_sun, 12);
    const float *V = &s_vcam._11;
    float f[3] = { sw[0] * V[0] + sw[1] * V[4] + sw[2] * V[8], sw[0] * V[1] + sw[1] * V[5] + sw[2] * V[9],
                   sw[0] * V[2] + sw[1] * V[6] + sw[2] * V[10] };
    norm3(f);
    out[0] = -f[0]; out[1] = -f[1]; out[2] = -f[2];
    return 1;
}

/* stage 6: the camera and view of this frame's 3D part (0 = no 3D view this frame) */
int shadow_camera(float V[16], float proj[4], RECT *vp, float *zmin, float *zmax)
{
    if (!s_nrecv || !s_have_cam) return 0;
    memcpy(V, &s_vcam._11, 64);
    memcpy(proj, s_proj, 16);
    vp->left = (LONG)s_vp.dwX; vp->top = (LONG)s_vp.dwY;
    vp->right = (LONG)(s_vp.dwX + (s_vp.dwWidth ? s_vp.dwWidth : (DWORD)G.rt_w));
    vp->bottom = (LONG)(s_vp.dwY + (s_vp.dwHeight ? s_vp.dwHeight : (DWORD)G.rt_h));
    *zmin = s_rmin[2]; *zmax = s_rmax[2];
    return 1;
}

/* ... and the game needs its back buffer now: the multisampled section ends as well */
void shadow_flush(void)
{
    shadow_flush_3d();
    msaa_end();
}

/* after Present: start the next frame */
void shadow_frame_end(void)
{
    shadow_flush();
    if (cfg.debug) {
        static DWORD t0;
        static long late;
        late += s_late;
        DWORD now = GetTickCount();
        if (!t0) t0 = now;
        if (now - t0 >= 10000 && s_frames) {
            ee_log("shadows: %.1f casters and %.2f ms per shadowed frame (%ld frames, %ld casters after the 3D pass)",
                   (double)s_casts / s_frames, s_tm / s_frames, s_frames, late);
            s_tm = 0; s_frames = 0; s_casts = 0; late = 0; t0 = now;
        }
    }
    s_ncast = 0; s_nrecv = 0; s_late = 0; s_lpts = 0;
    s_pending = 0; s_resolved = 0;
}
