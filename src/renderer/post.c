/*
 * EE2K Renderer stage 6 (EE2K 2.8) - the look of the 3D world, applied to the 3D view only (the HUD,
 * health bars, text and cursor are drawn afterwards and stay untouched):
 *  - colour per epoch: every epoch has its own light (warm amber in the Stone Age, golden in the
 *    Bronze Age, grey in the Dark Age, smoggy in the Industrial Age, cool blue in the Digital and
 *    Nano Ages ...). The epoch comes from its name in the top bar; a change fades in over 3 s.
 *  - bloom: a soft glow around the brightest parts of the picture (fire, explosions, white walls)
 *  - distance haze: the far part of the view fades a little into the epoch's air colour
 *  - weather: snow on winter maps, passing rain showers on grass maps (or forced in the ini)
 * Only pixels the 3D view drew this frame are touched (the linear depth target of stage 3 is not
 * 0 there): HUD areas the game keeps from frame to frame must never be processed twice.
 */
#include "d3d11_backend.h"

ID3DBlob *ee_compile(const char *src, const char *entry, const char *target);
int shadow_camera(float V[16], float proj[4], RECT *vp, float *zmin, float *zmax);

static const char *g_post_hlsl =
"#if MSAA_N > 1\n"
"Texture2DMS<float, MSAA_N> LZ : register(t1);\n"
"#define LZL(p) LZ.Load(int2(p), 0)\n"
"#else\n"
"Texture2D<float> LZ : register(t1);\n"
"#define LZL(p) LZ.Load(int3(p, 0))\n"
"#endif\n"
"#if MSAA_N > 1\n"
"Texture2DMS<float2, MSAA_N> LW : register(t4);\n"
"#define LWL(p) LW.Load(int2(p), 0)\n"
"#else\n"
"Texture2D<float2> LW : register(t4);\n"
"#define LWL(p) LW.Load(int3(p, 0))\n"
"#endif\n"
"#if MSAA_N > 1\n"
"Texture2DMS<float4, MSAA_N> LN : register(t5);\n"
"#define LNL(p) LN.Load(int2(p), 0)\n"
"#else\n"
"Texture2D<float4> LN : register(t5);\n"
"#define LNL(p) LN.Load(int3(p, 0))\n"
"#endif\n"
"Texture2D SC : register(t0); Texture2D B0 : register(t2); Texture2D B1 : register(t3);\n"
"SamplerState SL : register(s0);\n"
"cbuffer PC : register(b5) {\n"
"  float4 dst, src, px;       /* quad (NDC), source uv rect, x y = source texel, z w = target size */\n"
"  float4 wb, grade, shade;   /* white balance rgb + saturation; contrast, exposure, bloom threshold, bloom strength; shadow tint rgb */\n"
"  float4 haze, zr, wx, cam;  /* haze rgb + amount; near/far z, view rect y0 y1; weather type, amount, time, -; camera px, view x0 x1 */\n"
"  float4 pj, vq, sunv;       /* projection _11 _22 _31 _32; 3D view x y w h; towards the sun (view space) + strength */\n"
"  float4 r0, r1, r2, tr;     /* the camera: rows of its rotation and its translation (view = world * R + t) */\n"
"  float4 wp;                 /* water: on, strength, reflections, foam */\n"
"  float4 fx0, fx1;           /* 3.3: cloud shadows, snow on objects, wetness, snow on the ground; lights, heat shimmer, rain now, - */\n"
"  float4 lp[12], lc[12];     /* fires: view position + reach; colour + strength */\n"
"};\n"
"struct QO { float4 p : SV_Position; float2 uv : TEXCOORD0; };\n"
"QO vs_post(uint id : SV_VertexID) {\n"
"  float2 k = float2(id & 1, id >> 1); QO o;\n"
"  o.p = float4(lerp(dst.x, dst.z, k.x), lerp(dst.y, dst.w, k.y), 0, 1);\n"
"  o.uv = lerp(src.xy, src.zw, k); return o;\n"
"}\n"
"float lum(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }\n"
"float hash(float2 p) { p = frac(p * float2(123.34, 456.21)); p += dot(p, p + 45.32); return frac(p.x * p.y); }\n"
"float vnoise(float2 p) {\n"
"  float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);\n"
"  return lerp(lerp(hash(i), hash(i + float2(1, 0)), f.x), lerp(hash(i + float2(0, 1)), hash(i + 1), f.x), f.y);\n"
"}\n"
/* view-space position of pixel p at view depth z, and back */
"float3 vpos(float2 p, float z) {\n"
"  float2 n = float2((p.x - vq.x) / vq.z * 2 - 1, 1 - (p.y - vq.y) / vq.w * 2);\n"
"  return float3((n.x - pj.z) * z / pj.x, (n.y - pj.w) * z / pj.y, z);\n"
"}\n"
"float2 vpix(float3 q) {\n"
"  float2 n = float2(q.x * pj.x / q.z + pj.z, q.y * pj.y / q.z + pj.w);\n"
"  return float2(vq.x + (n.x + 1) * 0.5 * vq.z, vq.y + (1 - n.y) * 0.5 * vq.w);\n"
"}\n"
/* water: moving waves (normal from a sum of travelling sine waves in world space), the sky and the
   units / buildings / trees reflected (screen-space), sun glints, lighter shallows and foam along the shore */
"static float g_wk;\n"
"bool is_water(int2 ip, out float lwz, out float zs) {\n"
"  float2 w = wp.x > 0 ? LWL(ip) : 0; lwz = w.x; zs = LZL(ip);\n"
"  g_wk = saturate(w.y / 0.45);\n"                         /* where the game fades its water out, so do the effects */
"  return lwz > 0 && g_wk > 0.01 && !(zs < 0 && -zs < lwz - 0.05);\n"
"}\n"
"float3 water(float2 pp, float3 c0, float lwz, float zs, bool full) {\n"
"  float3 c = c0;\n"
"  float t = wx.z;\n"
"  float3 P = vpos(pp, lwz);\n"
"  float3 q = P - tr.xyz;\n"
"  float2 W = float2(dot(q, r0.xyz), dot(q, r1.xyz));\n"
"  static const float4 wd[4] = { float4(0.8, 0.6, 2.2, 1.3), float4(-0.5, 0.85, 3.1, 1.7), float4(0.95, -0.3, 5.3, 2.3), float4(-0.2, -0.98, 7.9, 2.9) };\n"
"  static const float wa[4] = { 0.05, 0.035, 0.02, 0.012 };\n"
"  float2 g = 0;\n"
"  [unroll] for (int k = 0; k < 4; k++) g += wa[k] * wd[k].z * cos(dot(wd[k].xy, W) * wd[k].z + t * wd[k].w) * wd[k].xy;\n"
"  g *= wp.y;\n"
"  float3 nw = normalize(float3(-g, 1));\n"
"  float3 N = normalize(nw.x * r0.xyz + nw.y * r1.xyz + nw.z * r2.xyz);\n"
"  float3 E = normalize(-P);\n"
"  float ndv = saturate(dot(N, E));\n"
"  float3 sky = lerp(haze.rgb, float3(0.42, 0.60, 0.84), 0.75);\n"
"  float fr = 0.10 + 0.5 * pow(1 - ndv, 3);\n"
"  float3 refl = sky; float hit = 0;\n"
"  if (full && wp.z > 0) {\n"
"    float3 R = reflect(-E, N);\n"
"    [loop] for (int s = 1; s <= 22; s++) {\n"
"      float3 Q = P + R * (0.04 * s + 0.012 * s * s);\n"
"      if (Q.z < 0.1) break;\n"
"      float2 sp = vpix(Q);\n"
"      if (sp.x < vq.x || sp.y < vq.y || sp.x >= vq.x + vq.z || sp.y >= vq.y + vq.w) break;\n"
"      float zo = LZL(int2(sp));\n"
"      if (zo < 0 && Q.z > -zo + 0.02 && Q.z + zo < 1.2) {\n"
"        refl = SC.Load(int3(sp, 0)).rgb;\n"
"        float2 e = min(sp - vq.xy, vq.xy + vq.zw - sp);\n"
"        hit = saturate(min(e.x, e.y) / 40) * (1 - s / 23.0) * wp.z;\n"
"        break;\n"
"      }\n"
"    }\n"
"  }\n"
"  c = lerp(c, sky, fr * 0.35 * wp.y);\n"
"  c = lerp(c, c * c * 1.25, 0.18 * wp.y);\n"
"  c = lerp(c, refl * 0.85, saturate(hit * (fr + 0.3)));\n"
"  float3 H = normalize(E + sunv.xyz);\n"
"  c += float3(1.0, 0.95, 0.85) * pow(saturate(dot(N, H)), 220) * 2.5 * sunv.w * wp.y;\n"
"  if (zs > 0 && wp.w > 0) {\n"
"    float dep = max(zs - lwz, 0);\n"
"    float sh = saturate(1 - dep / 1.4);\n"
"    c = lerp(c, c * float3(0.92, 1.08, 1.04) + float3(0.0, 0.03, 0.03), sh * 0.6);\n"
"    float n = vnoise(W * 3.0 + float2(t * 0.25, -t * 0.18)) + 0.5 * vnoise(W * 7.0 - t * 0.4);\n"
"    float band = sin(dep * 16 - t * 1.7 + n * 2.5) * 0.5 + 0.5;\n"
"    float foam = smoothstep(0.55, 0.05, dep) * smoothstep(0.45, 1.0, n * 0.75 + band * 0.5);\n"
"    c = lerp(c, float3(0.90, 0.94, 0.96), saturate(foam) * 0.6 * wp.w);\n"
"  }\n"
"  return lerp(c0, c, g_wk);\n"
"}\n"
/* bright pass at quarter size: 4 bilinear taps = a 4x4 box; pixels without 3D add nothing */
"float4 ps_bright(QO i) : SV_Target {\n"
"  float2 t = px.xy;\n"
"  float3 c = 0; float n = 0;\n"
"  [unroll] for (int k = 0; k < 4; k++) {\n"
"    float2 o = float2(k & 1 ? 1 : -1, k & 2 ? 1 : -1) * t;\n"
"    float2 uv = i.uv + o;\n"
"    int2 ip = int2(uv * px.zw);\n"
"    if (LZL(ip) != 0) { c += SC.SampleLevel(SL, uv, 0).rgb; n += 1; }\n"
"  }\n"
"  if (n == 0) return 0;\n"
"  c /= n;\n"
"  { int2 ic = int2(i.uv * px.zw); float lwz, zs; if (is_water(ic, lwz, zs)) c = water(ic + 0.5, c, lwz, zs, false); }\n"
"  float l = lum(c), w = saturate((l - grade.z) / max(1 - grade.z, 0.05));\n"
"  return float4(c * w * w, 1);\n"
"}\n"
"float4 ps_down(QO i) : SV_Target {\n"
"  float2 t = px.xy; float3 c = 0;\n"
"  [unroll] for (int k = 0; k < 4; k++) c += SC.SampleLevel(SL, i.uv + float2(k & 1 ? 1 : -1, k & 2 ? 1 : -1) * t, 0).rgb;\n"
"  return float4(c * 0.25, 1);\n"
"}\n"
/* 9-tap gaussian as 5 bilinear taps; px.xy = one texel along the blur direction */
"float4 ps_blur(QO i) : SV_Target {\n"
"  float2 d = px.xy;\n"
"  float3 c = SC.SampleLevel(SL, i.uv, 0).rgb * 0.2270270;\n"
"  c += (SC.SampleLevel(SL, i.uv + d * 1.3846154, 0).rgb + SC.SampleLevel(SL, i.uv - d * 1.3846154, 0).rgb) * 0.3162162;\n"
"  c += (SC.SampleLevel(SL, i.uv + d * 3.2307692, 0).rgb + SC.SampleLevel(SL, i.uv - d * 3.2307692, 0).rgb) * 0.0702703;\n"
"  return float4(c, 1);\n"
"}\n"
/* falling snow: three layers of flakes in a grid of cells, each layer a different size, speed and parallax */
"float snow(float2 p, float t) {\n"
"  float a = 0;\n"
"  [unroll] for (int L = 0; L < 3; L++) {\n"
"    float s = L == 0 ? 1.0 : (L == 1 ? 0.72 : 0.5);\n"
"    float cell = 96 * s;\n"
"    float2 q = (p + cam.xy * (0.55 + 0.25 * L)) / cell;\n"
"    q.y -= t * (0.55 + 0.25 * L) / s * 0.35;\n"
"    q.x += sin(t * 0.6 + q.y * 1.7 + L * 2.1) * 0.18;\n"
"    float2 id = floor(q), f = frac(q);\n"
"    float h = hash(id + L * 17.0);\n"
"    if (h < 1 - wx.y * (0.55 + 0.2 * L)) continue;\n"
"    float2 c = 0.2 + 0.6 * float2(hash(id + 3.1 + L), hash(id + 7.7 + L));\n"
"    float r = (4.6 - L * 0.9) / cell;\n"
"    float d = length((f - c) * float2(1, 1));\n"
"    a += smoothstep(r, r * 0.2, d) * (1.0 - 0.12 * L);\n"
"  }\n"
"  return saturate(a);\n"
"}\n"
/* rain: thin slanted streaks in tall cells */
"float rain(float2 p, float t) {\n"
"  float a = 0;\n"
"  [unroll] for (int L = 0; L < 3; L++) {\n"
"    float2 cs = float2(28, 190) * (1 - 0.18 * L);\n"
"    float2 q = p + cam.xy * (0.7 + 0.2 * L);\n"
"    q.x += q.y * 0.18;\n"
"    q /= cs;\n"
"    q.y -= t * (5.5 + 1.5 * L);\n"
"    float2 id = floor(q), f = frac(q);\n"
"    float h = hash(id + L * 11.0);\n"
"    if (h < 1 - wx.y * 0.55) continue;\n"
"    float x0 = 0.15 + 0.7 * hash(id + 5.3 + L), y0 = 0.6 * hash(id + 9.1 + L);\n"
"    float w = 1.5 / cs.x, len = 0.36;\n"
"    float k = smoothstep(w, 0, abs(f.x - x0)) * smoothstep(0, 0.05, f.y - y0) * smoothstep(len, len - 0.15, f.y - y0);\n"
"    a += k * (0.8 - 0.15 * L);\n"
"  }\n"
"  return saturate(a);\n"
"}\n"
"float4 ps_final(QO i) : SV_Target {\n"
"  int2 ip = int2(i.p.xy);\n"
"  float zs0 = LZL(ip), z = abs(zs0);\n"
"  if (z == 0) discard;\n"
"  float t = wx.z;\n"
"  float3 P = vpos(i.p.xy, z);\n"
"  float2 sp = i.p.xy;\n"
"  int nl = (int)fx1.x;\n"
/* 3.3: the air above a fire shimmers: the picture is read a few pixels off, in a column over the flames */
"  if (nl > 0 && fx1.y > 0) {\n"
"    float am = 0;\n"
"    [loop] for (int k = 0; k < nl; k++) {\n"
"      float2 q = vpix(lp[k].xyz);\n"
"      float pr = max(lp[k].w * 0.22 * pj.y / lp[k].z * vq.w * 0.5, 6.0);\n"
"      float2 d = sp - q;\n"
"      am += saturate(1 - abs(d.x) / pr) * saturate(1 + d.y / (3.5 * pr)) * saturate(1 - d.y / (0.4 * pr)) * lc[k].w;\n"
"    }\n"
"    am = saturate(am) * fx1.y;\n"
"    if (am > 0.01) {\n"
"      float s = vq.w / 1440;\n"
"      float2 nq = sp * (0.05 / s);\n"
"      float2 o = float2(vnoise(nq + float2(0, t * 5)), vnoise(nq + float2(31.7, t * 5))) - 0.5;\n"
"      sp = clamp(sp + o * am * 8 * s, vq.xy + 0.5, vq.xy + vq.zw - 1.5);\n"
"    }\n"
"  }\n"
"  float3 c = SC.Load(int3(sp, 0)).rgb;\n"
"  float lwz, zsw; bool wat = is_water(ip, lwz, zsw);\n"
"  if (wat) c = water(i.p.xy, c, lwz, zsw, true);\n"
"  float3 q3 = P - tr.xyz;\n"
"  float2 W = float2(dot(q3, r0.xyz), dot(q3, r1.xyz));\n"
"  float4 nc = LNL(ip);\n"
"  float3 N = dot(nc.xyz, nc.xyz) > 0.01 ? normalize(nc.xyz) : r2.xyz;\n"
"  bool obj = zs0 < 0;\n"
"  float up = dot(N, r2.xyz);\n"
/* 3.3: snow settles: on roofs, rocks and other tops, speckled on trees, in growing patches on the ground */
"  if (!wat && (fx0.y > 0 || fx0.w > 0)) {\n"
"    float l0 = lum(c);\n"
"    float3 sc = float3(0.93, 0.95, 1.0) * saturate(0.22 + l0 * 2.3);\n"   /* as bright as the light there (dark under the fog of war) */
"    float vis = smoothstep(0.012, 0.08, l0);\n"
"    float n = vnoise(W * 4.0) * 0.6 + vnoise(W * 11.0) * 0.4;\n"
"    float s = 0;\n"
"    if (obj) s = nc.w < -0.25 ? fx0.y * smoothstep(0.06, 0.26, l0 + (n - 0.5) * 0.12) * 0.8 : fx0.y * smoothstep(0.5, 0.8, up + (n - 0.5) * 0.25);\n"
"    else s = saturate((fx0.w * 1.3 - n) / 0.3) * smoothstep(0.5, 0.8, up);\n"
"    c = lerp(c, sc, s * 0.88 * vis);\n"
"  }\n"
/* 3.3: rain: the ground gets darker, puddles mirror the sky and the sun, then it dries */
"  if (!wat && fx0.z > 0) {\n"
"    float wet = fx0.z;\n"
"    if (!obj) {\n"
"      float pn = vnoise(W * 0.8) * 0.65 + vnoise(W * 2.6) * 0.35;\n"
"      float lit = saturate(lum(c) * 4);\n"                    /* nothing to mirror under the fog of war */
"      float pud = smoothstep(0.60, 0.74, pn) * saturate(wet * 1.5 - 0.3) * smoothstep(0.9, 0.97, up) * lit;\n"
"      c *= lerp(1, 0.80, wet);\n"
"      float3 E = normalize(-P);\n"
"      float2 rp = fx1.z > 0 ? (float2(vnoise(W * 9 + t * 3), vnoise(W * 9 - t * 3 + 5)) - 0.5) * 0.10 * fx1.z : 0;\n"
"      float3 Nw = normalize(r2.xyz + rp.x * r0.xyz + rp.y * r1.xyz);\n"
"      float fr = 0.14 + 0.6 * pow(1 - saturate(dot(Nw, E)), 3);\n"
"      float3 sky = lerp(haze.rgb, float3(0.55, 0.62, 0.72), 0.6) * 0.75;\n"
"      c = lerp(c, sky, pud * fr);\n"
"      float3 H = normalize(E + sunv.xyz);\n"
"      c += float3(1, 0.96, 0.88) * pow(saturate(dot(Nw, H)), 160) * (pud * 1.2 + wet * 0.08) * sunv.w;\n"
"      c += sky * 0.05 * wet * lit * pow(1 - saturate(dot(N, E)), 2);\n"
"    } else c *= lerp(1, 0.90, wet);\n"
"  }\n"
/* 3.3: cloud shadows drift across the map */
"  if (fx0.x > 0) {\n"
"    float2 cw = W * 0.045 + float2(t * 0.016, t * 0.009);\n"
"    float n = vnoise(cw) * 0.6 + vnoise(cw * 2.3 + 3.7) * 0.3 + vnoise(cw * 5.1) * 0.1;\n"
"    c *= 1 - fx0.x * 0.30 * smoothstep(0.46, 0.70, n);\n"
"  }\n"
/* 3.3: fires and explosions light up what is around them */
"  if (nl > 0) {\n"
"    float3 add = 0;\n"
"    [loop] for (int k = 0; k < nl; k++) {\n"
"      float3 d = lp[k].xyz - P; float dist = length(d);\n"
"      float a = saturate(1 - dist / lp[k].w); a *= a;\n"
"      if (a > 0) add += lc[k].rgb * (a * (0.35 + 0.65 * saturate(dot(N, d / max(dist, 1e-4)) + 0.2)) * lc[k].w);\n"
"    }\n"
"    c = c * (1 + add * 1.7) + add * 0.06;\n"
"  }\n"
/* colour per epoch: white balance, saturation, a soft S-curve, a tint in the shadows */
"  c *= grade.y;\n"
"  c *= wb.rgb;\n"
"  float l = lum(c);\n"
"  c = lerp(l.xxx, c, wb.w);\n"
"  c = saturate(c);\n"
"  c = lerp(c, c * c * (3 - 2 * c), grade.x);\n"
"  c += shade.rgb * (1 - saturate(l * 2.2)) * 0.5;\n"
/* distance haze: towards the far edge of the view */
"  float zn = zr.x, zf = zr.y;\n"
"  float zt = abs(LZL(int2((cam.z + cam.w) * 0.5, zr.z + (zr.w - zr.z) * 0.06)));\n"
"  float zb = abs(LZL(int2((cam.z + cam.w) * 0.5, zr.z + (zr.w - zr.z) * 0.88)));\n"
"  if (zt > 0 && zb > 0 && zt > zb) { zn = zb; zf = zt; }\n"
"  float hz = zf > zn ? saturate((z - zn) / (zf - zn)) : 0;\n"
/* 3.9.1: the air between the camera and the far land - it gathers smoothly (not a band), the far land
   loses colour and contrast first, and the air is lighter towards the horizon. Unexplored (black) land
   stays dark (3.3). */
"  float keep = saturate(lum(c) * 5 + 0.1);\n"
"  float ae = haze.w * (1 - exp(-2.6 * hz * hz)) / (1 - exp(-2.6));\n"
"  float3 air = haze.rgb * (0.94 + 0.14 * hz);\n"
"  c = lerp(c, lum(c).xxx * 0.55 + c * 0.45, saturate(ae * 1.6) * 0.5 * keep);\n"
"  c = lerp(c, air, ae * keep);\n"
/* 3.9.1: ground mist: thin patches lying on the land that drift slowly (world-fixed, so they stay on the
   land when the camera moves), denser towards the distance; units, trees and buildings stand out of it.
   Its amount comes with the age and the weather. */
"  if (wx.w > 0) {\n"
"    float2 mw = W * 0.05 + float2(t * 0.012, -t * 0.007);\n"
"    float n = vnoise(mw) * 0.6 + vnoise(mw * 2.6 + 5.3) * 0.4;\n"
"    float m = wx.w * smoothstep(0.38, 0.80, n) * (0.30 + 0.70 * hz) * keep * (zs0 < 0 ? 0.3 : 1.0);\n"
"    c = lerp(c, lerp(air, float3(0.90, 0.92, 0.95), 0.4), saturate(m * 1.6) * 0.42);\n"
"  }\n"
/* bloom: quarter size (tight) and sixteenth size (wide) */
"  float2 uv = i.p.xy / px.zw;\n"
"  float3 b = B0.SampleLevel(SL, uv, 0).rgb * 0.65 + B1.SampleLevel(SL, uv, 0).rgb * 0.55;\n"
"  c += b * grade.w;\n"
/* weather */
"  if (wx.x == 1) {\n"
"    c = lerp(c, c * float3(0.94, 0.98, 1.06) + 0.03, wx.y * 0.6);\n"
"    c = lerp(c, float3(0.97, 0.98, 1.0), snow(i.p.xy, wx.z) * 0.85);\n"
"  } else if (wx.x == 2) {\n"
"    float g = lum(c);\n"
"    c = lerp(c, lerp(g.xxx, c, 0.8) * float3(0.86, 0.9, 0.96), wx.y * 0.8);\n"
"    c = lerp(c, float3(0.80, 0.86, 0.92), rain(i.p.xy, wx.z) * 0.6);\n"
"  }\n"
"  return float4(saturate(c), 1);\n"
"}\n";

typedef struct { float dst[4], src[4], px[4], wb[4], grade[4], shade[4], haze[4], zr[4], wx[4], cam[4];
                 float pj[4], vq[4], sunv[4], r0[4], r1[4], r2[4], tr[4], wp[4];
                 float fx0[4], fx1[4], lp[12][4], lc[12][4]; } PC;

/* epoch looks: white balance (warm + / cool -), green tint, saturation, contrast, exposure,
   haze colour and amount, shadow tint, bloom factor */
typedef struct { float warm, green, sat, con, expo, hr, hg, hb, ha, sr, sg, sb, bloom; } Look;
static const Look looks[15] = {
    /* 0 unknown */      { 0.00f,  0.000f, 1.00f, 0.08f, 1.00f, 0.74f, 0.76f, 0.78f, 0.16f,  0.000f,  0.000f,  0.000f, 1.0f },
    /* 1 Prehistoric */  { 0.07f,  0.010f, 0.92f, 0.12f, 1.00f, 0.86f, 0.74f, 0.56f, 0.22f,  0.020f,  0.008f, -0.010f, 1.0f },
    /* 2 Stone */        { 0.06f,  0.010f, 0.95f, 0.12f, 1.00f, 0.85f, 0.75f, 0.58f, 0.20f,  0.018f,  0.008f, -0.008f, 1.0f },
    /* 3 Copper */       { 0.055f, 0.005f, 1.00f, 0.10f, 1.00f, 0.86f, 0.76f, 0.58f, 0.18f,  0.020f,  0.006f, -0.008f, 1.0f },
    /* 4 Bronze */       { 0.05f,  0.000f, 1.02f, 0.10f, 1.01f, 0.85f, 0.77f, 0.60f, 0.18f,  0.018f,  0.008f, -0.006f, 1.1f },
    /* 5 Dark */         { -0.01f, 0.010f, 0.86f, 0.14f, 0.97f, 0.62f, 0.66f, 0.70f, 0.24f, -0.004f,  0.004f,  0.016f, 0.9f },
    /* 6 Middle */       { 0.015f, 0.005f, 0.94f, 0.10f, 1.00f, 0.72f, 0.72f, 0.70f, 0.20f,  0.004f,  0.004f,  0.006f, 1.0f },
    /* 7 Renaissance */  { 0.04f,  0.000f, 1.06f, 0.08f, 1.02f, 0.84f, 0.78f, 0.66f, 0.16f,  0.012f,  0.006f,  0.000f, 1.1f },
    /* 8 Imperial */     { 0.02f,  0.000f, 1.04f, 0.10f, 1.01f, 0.78f, 0.78f, 0.74f, 0.16f,  0.006f,  0.004f,  0.004f, 1.0f },
    /* 9 Industrial */   { 0.035f, 0.010f, 0.84f, 0.12f, 0.98f, 0.66f, 0.60f, 0.50f, 0.28f,  0.012f,  0.006f, -0.004f, 0.9f },
    /* 10 World War I */ { 0.00f,  0.015f, 0.80f, 0.14f, 0.97f, 0.62f, 0.63f, 0.57f, 0.26f,  0.000f,  0.008f,  0.006f, 0.9f },
    /* 11 World War II */{ -0.015f,0.010f, 0.84f, 0.13f, 0.98f, 0.63f, 0.65f, 0.66f, 0.24f, -0.002f,  0.004f,  0.012f, 1.0f },
    /* 12 Modern */      { -0.035f,0.000f, 1.00f, 0.10f, 1.00f, 0.68f, 0.76f, 0.86f, 0.18f, -0.006f,  0.000f,  0.016f, 1.1f },
    /* 13 Digital */     { -0.05f,-0.005f, 1.04f, 0.12f, 1.00f, 0.62f, 0.74f, 0.90f, 0.18f, -0.010f,  0.002f,  0.022f, 1.2f },
    /* 14 Nano */        { -0.06f, 0.010f, 1.08f, 0.12f, 1.02f, 0.58f, 0.80f, 0.90f, 0.18f, -0.012f,  0.008f,  0.022f, 1.3f },
};

int g_epoch;                                 /* 1..14 from the top bar (text.c), 0 unknown */
int g_world_off;                             /* debug A/B: a file "ee2k_world_off" next to the game turns 2.8's look off */
static int s_force_epoch = -1, s_force_weather = -2, s_fire_test;
static Look s_cur;                           /* the look on screen (fades towards the epoch's) */
static int s_cur_ok;
static DWORD s_last_tick;

static int s_ok = -1, s_built_for = -1;
static ID3D11VertexShader *s_vs;
static ID3D11PixelShader *s_ps_bright, *s_ps_down, *s_ps_blur, *s_ps_final;
static ID3D11Buffer *s_cb;
static ID3D11Texture2D *s_scene;
static ID3D11ShaderResourceView *s_scene_srv;
static ID3D11Texture2D *s_b[4];              /* quarter a/b, sixteenth a/b */
static ID3D11RenderTargetView *s_b_rtv[4];
static ID3D11ShaderResourceView *s_b_srv[4];
static int s_w, s_h, s_qw, s_qh, s_sw, s_sh;

/* terrain climate for the weather: what the ground textures look like */
static double s_snow_w, s_sand_w, s_all_w;
static int s_climate;                        /* 0 unknown / grass, 1 winter, 2 desert */
static DWORD s_climate_tick;
static float s_camx, s_camy;
static float s_prevV[16];
static int s_prev_ok;

/* 3.3: fires seen in the 3D view (d3d_device.c reports flame sprites), as lights in the world */
typedef struct { int used; float w[3], rad, col[3], target, cur; DWORD seen; } Fire;
#define NFIRE 32
static Fire s_fire[NFIRE];
static float s_snow, s_wet, s_rain_now;

float post_rain(void) { return s_rain_now; }

void post_note_fire(const float w[3], float radius, const float rgb[3], float strength)
{
    if (strength <= 0.02f) return;
    float s = strength * (radius * 1.2f < 0.3f ? 0.3f : radius * 1.2f > 1.0f ? 1.0f : radius * 1.2f);
    Fire *f = NULL, *fr = NULL;
    for (int i = 0; i < NFIRE; i++) {
        Fire *q = &s_fire[i];
        if (!q->used) { if (!fr) fr = q; continue; }
        float dx = q->w[0] - w[0], dy = q->w[1] - w[1], dz = q->w[2] - w[2], lim = q->rad > 1.0f ? q->rad : 1.0f;
        if (dx * dx + dy * dy + dz * dz < lim * lim) { f = q; break; }
    }
    if (!f) {
        if (!fr) return;
        f = fr;
        memset(f, 0, sizeof *f);
        f->used = 1;
        memcpy(f->w, w, 12);
        f->rad = radius;
    }
    float mx = rgb[0] > rgb[1] ? rgb[0] : rgb[1];
    if (rgb[2] > mx) mx = rgb[2];
    if (mx < 1e-3f) mx = 1;
    const float base[3] = { 1.0f, 0.62f, 0.26f };
    for (int k = 0; k < 3; k++) f->col[k] = 0.5f * rgb[k] / mx + 0.5f * base[k];
    if (f->seen != G.frames + 1) { f->seen = G.frames + 1; f->target = 0; }
    f->target += s;
    if (f->target > 1.6f) f->target = 1.6f;
    for (int k = 0; k < 3; k++) f->w[k] += (w[k] - f->w[k]) * 0.3f;
    if (radius > f->rad) f->rad = radius; else f->rad += (radius - f->rad) * 0.1f;
}

static void release_targets(void)
{
    SAFE_RELEASE(s_scene_srv); SAFE_RELEASE(s_scene);
    for (int i = 0; i < 4; i++) { SAFE_RELEASE(s_b_srv[i]); SAFE_RELEASE(s_b_rtv[i]); SAFE_RELEASE(s_b[i]); }
    s_w = s_h = 0;
}

void post_release(void) { release_targets(); }

int post_enabled(void) { return cfg.post && G.fl >= D3D_FEATURE_LEVEL_10_0; }

static int init_shaders(void)
{
    if (s_ok >= 0 && s_built_for == g_msaa) return s_ok;
    SAFE_RELEASE(s_vs); SAFE_RELEASE(s_ps_bright); SAFE_RELEASE(s_ps_down); SAFE_RELEASE(s_ps_blur); SAFE_RELEASE(s_ps_final);
    SAFE_RELEASE(s_cb);
    s_ok = 0;
    s_built_for = g_msaa;
    static char src[40000];
    snprintf(src, sizeof src, "#define MSAA_N %d\n%s", g_msaa > 1 ? g_msaa : 1, g_post_hlsl);
    ID3DBlob *vs = ee_compile(src, "vs_post", "vs_4_0"), *b = ee_compile(src, "ps_bright", "ps_4_0"),
             *dn = ee_compile(src, "ps_down", "ps_4_0"), *bl = ee_compile(src, "ps_blur", "ps_4_0"),
             *fi = ee_compile(src, "ps_final", "ps_4_0");
    int ok = vs && b && dn && bl && fi &&
        SUCCEEDED(ID3D11Device_CreateVertexShader(G.dev, ID3D10Blob_GetBufferPointer(vs), ID3D10Blob_GetBufferSize(vs), NULL, &s_vs)) &&
        SUCCEEDED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(b), ID3D10Blob_GetBufferSize(b), NULL, &s_ps_bright)) &&
        SUCCEEDED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(dn), ID3D10Blob_GetBufferSize(dn), NULL, &s_ps_down)) &&
        SUCCEEDED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(bl), ID3D10Blob_GetBufferSize(bl), NULL, &s_ps_blur)) &&
        SUCCEEDED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(fi), ID3D10Blob_GetBufferSize(fi), NULL, &s_ps_final));
    SAFE_RELEASE(vs); SAFE_RELEASE(b); SAFE_RELEASE(dn); SAFE_RELEASE(bl); SAFE_RELEASE(fi);
    if (ok) {
        D3D11_BUFFER_DESC bd = { sizeof(PC), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
        ok = SUCCEEDED(ID3D11Device_CreateBuffer(G.dev, &bd, NULL, &s_cb));
    }
    if (!ok) { ee_log("world look shaders unavailable: bloom, epoch colour and weather off"); return 0; }
    s_ok = 1;
    return 1;
}

static int make_rt(int w, int h, DXGI_FORMAT f, ID3D11Texture2D **t, ID3D11RenderTargetView **r, ID3D11ShaderResourceView **s)
{
    D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, f, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                (r ? D3D11_BIND_RENDER_TARGET : 0) | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, t))) return 0;
    if (r && FAILED(ID3D11Device_CreateRenderTargetView(G.dev, (ID3D11Resource *)*t, NULL, r))) return 0;
    return SUCCEEDED(ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)*t, NULL, s));
}

static int ensure_targets(void)
{
    if (s_scene && s_w == G.rt_w && s_h == G.rt_h) return 1;
    release_targets();
    s_w = G.rt_w; s_h = G.rt_h;
    s_qw = (s_w + 3) / 4; s_qh = (s_h + 3) / 4;
    s_sw = (s_qw + 3) / 4; s_sh = (s_qh + 3) / 4;
    int ok = make_rt(s_w, s_h, DXGI_FORMAT_B8G8R8A8_UNORM, &s_scene, NULL, &s_scene_srv);
    for (int i = 0; i < 4 && ok; i++)
        ok = make_rt(i < 2 ? s_qw : s_sw, i < 2 ? s_qh : s_sh, DXGI_FORMAT_R16G16B16A16_FLOAT, &s_b[i], &s_b_rtv[i], &s_b_srv[i]);
    if (!ok) { ee_log("world look targets %dx%d failed: off", s_w, s_h); release_targets(); return 0; }
    return 1;
}

/* ---- epoch from the top bar (text.c calls this for text drawn at the top of the screen) */
int post_note_text(const char *s, int x, int y)
{
    if (y > 60 || x < G.rt_w / 5 || x > G.rt_w * 4 / 5) return 0;
    if (!strstr(s, "Age") && !strstr(s, "Renaissance")) return 0;
    /* the more specific names first ("World War II" before "World War I") */
    static const struct { const char *k; int e; } names[] = {
        { "Prehistoric", 1 }, { "Stone", 2 }, { "Copper", 3 }, { "Bronze", 4 }, { "Dark", 5 }, { "Middle", 6 },
        { "Renaissance", 7 }, { "Imperial", 8 }, { "Industrial", 9 }, { "WW2", 11 }, { "World War II", 11 }, { "WW1", 10 },
        { "World War I", 10 }, { "Modern", 12 }, { "Digital", 13 }, { "Nano", 14 } };
    int e = 0;
    for (size_t i = 0; i < sizeof names / sizeof names[0] && !e; i++)
        if (strstr(s, names[i].k)) e = names[i].e;
    if (e && e != g_epoch) { ee_log("epoch: %s (%d)", s, e); g_epoch = e; }
    return e != 0;                       /* 3.9.6: this is the age name in the top bar */
}

/* ---- the game's water layer: a texture that is blue on average */
int post_is_water(const Surf *t)
{
    if (!t || !t->root || !t->root->avg_ok || !cfg.water) return 0;
    const float *a = t->root->avg;
    return a[2] > a[0] + 0.08f && a[2] > 0.28f && a[2] >= a[1] - 0.04f;
}

/* ---- climate: the average colour of every ground texture, weighted by how much ground uses it */
void post_note_ground(const Surf *t, int nv)
{
    if (!t || !t->root || !t->root->avg_ok || nv <= 0) return;
    const float *a = t->root->avg;
    float mx = a[0] > a[1] ? (a[0] > a[2] ? a[0] : a[2]) : (a[1] > a[2] ? a[1] : a[2]);
    float mn = a[0] < a[1] ? (a[0] < a[2] ? a[0] : a[2]) : (a[1] < a[2] ? a[1] : a[2]);
    s_all_w += nv;
    if (mn > 0.62f && mx - mn < 0.12f && a[2] >= a[0] - 0.02f) s_snow_w += nv;      /* cool white, not light sand */
    else if (a[0] > 0.5f && a[0] >= a[1] && a[1] > a[2] && a[0] - a[2] > 0.16f && a[1] > 0.38f) s_sand_w += nv;
}

static void update_climate(void)
{
    DWORD now = GetTickCount();
    if (!s_climate_tick) s_climate_tick = now;
    if (now - s_climate_tick < 4000) return;
    s_climate_tick = now;
    if (s_all_w < 500) return;
    double snow = s_snow_w / s_all_w, sand = s_sand_w / s_all_w;
    int c = snow > 0.30 ? 1 : (sand > 0.45 ? 2 : 0);
    if (c != s_climate) ee_log("map climate: %s (ground: %.0f%% snow, %.0f%% sand)", c == 1 ? "winter" : c == 2 ? "desert" : "grass",
                               snow * 100, sand * 100);
    s_climate = c;
    s_snow_w = s_sand_w = s_all_w = 0;
}

static void set_quad(PC *c, const RECT *r, int tw, int th)
{
    c->dst[0] = r->left * 2.0f / tw - 1; c->dst[1] = 1 - r->top * 2.0f / th;
    c->dst[2] = r->right * 2.0f / tw - 1; c->dst[3] = 1 - r->bottom * 2.0f / th;
}

static void pass(PC *c, ID3D11RenderTargetView *rt, int tw, int th, ID3D11PixelShader *ps, ID3D11ShaderResourceView *srv0)
{
    ID3D11DeviceContext *x = G.ctx;
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &rt, NULL);
    D3D11_VIEWPORT vp = { 0, 0, (float)tw, (float)th, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)s_cb, 0, NULL, c, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &srv0);
    ID3D11DeviceContext_PSSetShader(x, ps, NULL, 0);
    ID3D11DeviceContext_Draw(x, 4, 0);
    ID3D11ShaderResourceView *none = NULL;
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &none);
}

static void lerp_look(Look *a, const Look *b, float k)
{
    float *p = (float *)a;
    const float *q = (const float *)b;
    for (size_t i = 0; i < sizeof(Look) / sizeof(float); i++) p[i] += (q[i] - p[i]) * k;
}

/* the 3D part of the frame is complete (called after the shadow pass) */
void post_apply(void)
{
    static unsigned s_rl;
    if (++s_rl % 24 == 0) {        /* a file "ee2k_reload" next to the game: read the settings again (tests, tools) */
        char p[MAX_PATH];
        snprintf(p, sizeof p, "%s\\ee2k_reload", g_dir);
        if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) { extern void ee2k_reload_config(void); DeleteFileA(p); ee2k_reload_config(); }
    }
    if (cfg.debug && G.frames % 4 == 0) {
        char p[MAX_PATH];
        snprintf(p, sizeof p, "%s\\ee2k_world_off", g_dir);
        int off = GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
        if (off != g_world_off) ee_log("world look %s (debug switch)", off ? "off" : "on");
        g_world_off = off;
        s_force_epoch = -1;
        s_force_weather = -2;
        snprintf(p, sizeof p, "%s\\ee2k_weather_snow", g_dir);
        if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) s_force_weather = 1;
        snprintf(p, sizeof p, "%s\\ee2k_weather_rain", g_dir);
        if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) s_force_weather = 2;
        snprintf(p, sizeof p, "%s\\ee2k_fire_test", g_dir);
        s_fire_test = GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
        for (int e = 0; e <= 14; e++) {
            snprintf(p, sizeof p, "%s\\ee2k_epoch_%d", g_dir, e);
            if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) s_force_epoch = e;
        }
    }
    if (!post_enabled() || !G.lz_srv || g_world_off) return;
    float V[16], proj[4], zmin, zmax;
    RECT vr;
    if (!shadow_camera(V, proj, &vr, &zmin, &zmax)) return;
    if (!init_shaders() || !ensure_targets()) return;
    double t0 = cfg.debug ? ee_now() : 0;
    ID3D11DeviceContext *x = G.ctx;

    /* the look: fade towards the current epoch's */
    DWORD now = GetTickCount();
    static DWORD match_t0;
    if (!match_t0 || now - s_last_tick > 20000) {                   /* a new match (or back from the menus) */
        match_t0 = now;
        s_snow = s_wet = 0;
        memset(s_fire, 0, sizeof s_fire);
    }
    float dt = s_last_tick ? (now - s_last_tick) / 1000.0f : 0;
    s_last_tick = now;
    int ep = s_force_epoch >= 0 ? s_force_epoch : g_epoch;
    const Look *want = &looks[ep >= 0 && ep <= 14 ? ep : 0];
    if (!s_cur_ok) { s_cur = *want; s_cur_ok = 1; }
    else lerp_look(&s_cur, want, dt > 0.5f ? 1.0f : 1 - expf(-dt / 1.0f));
    Look L = s_cur;
    float m = cfg.epoch_look * 1.4f;
    update_climate();

    /* weather */
    int wtype = 0;
    float wamt = 0;
    int want_w = s_force_weather > -2 ? s_force_weather : cfg.weather;   /* -1 auto, 0 off, 1 snow, 2 rain */
    if (want_w == -1) {
        if (s_climate == 1) { wtype = 1; wamt = 0.7f; }
        else if (s_climate == 0 && s_all_w >= 0) {
            /* passing showers on grass maps: 80 s of rain every 7 minutes, fading in and out */
            float ph = fmodf((now - match_t0) / 1000.0f, 480.0f);     /* the first shower 5 minutes in */
            if (ph > 300.0f && ph < 380.0f) {
                float k = (ph - 300.0f) / 80.0f;
                wtype = 2; wamt = sinf(k * 3.14159265f);
                wamt = wamt > 0.6f ? 1.0f : wamt / 0.6f;
                wamt *= 0.8f;
            }
        }
    } else if (want_w == 1) { wtype = 1; wamt = 0.8f; }
    else if (want_w == 2) { wtype = 2; wamt = 0.85f; }
    wamt *= cfg.weather_amount;
    if (wamt <= 0.01f) wtype = 0;

    /* camera motion for the weather's parallax: where the world point under the view centre moved */
    if (wtype) {
        float zc = (zmin + zmax) * 0.5f;
        if (zc < 1) zc = 1;
        if (s_prev_ok) {
            /* world position of view point (0,0,zc) last frame: invert the previous rigid view matrix */
            const float *P = s_prevV;
            float t[3] = { -P[12], -P[13], zc - P[14] };
            float w[3] = { t[0] * P[0] + t[1] * P[1] + t[2] * P[2], t[0] * P[4] + t[1] * P[5] + t[2] * P[6],
                           t[0] * P[8] + t[1] * P[9] + t[2] * P[10] };
            float vx = w[0] * V[0] + w[1] * V[4] + w[2] * V[8] + V[12], vy = w[0] * V[1] + w[1] * V[5] + w[2] * V[9] + V[13];
            float sx = vx * proj[0] / zc * (vr.right - vr.left) * 0.5f, sy = -vy * proj[1] / zc * (vr.bottom - vr.top) * 0.5f;
            if (fabsf(sx) < 400 && fabsf(sy) < 400) { s_camx += sx; s_camy += sy; }
        }
        s_camx = fmodf(s_camx, 100000.0f); s_camy = fmodf(s_camy, 100000.0f);
    }
    memcpy(s_prevV, V, sizeof s_prevV);
    s_prev_ok = 1;

    PC c;
    memset(&c, 0, sizeof c);
    /* 3.3: what the weather leaves behind. Snow builds up while it snows and melts slowly afterwards (winter
       maps keep it on roofs and trees); rain soaks the ground quickly and it dries in a minute or so */
    float fdt = dt > 0.2f ? 0.2f : dt;
    if (s_force_weather > -2) fdt *= 8;                               /* debug: forced weather runs fast */
    s_rain_now = wtype == 2 ? wamt : 0;
    if (cfg.ground_weather) {
        s_snow += wtype == 1 ? fdt / 40.0f : -fdt / 90.0f;
        s_wet += wtype == 2 ? fdt / 12.0f : -fdt / 70.0f;
        s_snow = s_snow < 0 ? 0 : s_snow > 1 ? 1 : s_snow;
        s_wet = s_wet < 0 ? 0 : s_wet > 1 ? 1 : s_wet;
        c.fx0[1] = s_climate == 1 && s_snow < 0.8f ? 0.8f : s_snow;
        c.fx0[2] = s_wet;
        c.fx0[3] = s_climate == 1 ? 0 : s_snow * 0.9f;
    } else s_snow = s_wet = 0;
    c.fx0[0] = cfg.cloud_shadows * (1 - 0.6f * s_rain_now) * (wtype == 1 ? 0.5f : 1.0f);
    c.fx1[2] = s_rain_now;
    /* fires: fade towards what was seen this frame, the 12 strongest become lights */
    if (s_fire_test) {
        /* where the middle of the view meets the plane z = 2.4 (about the ground of the test map plus a little) */
        float tv[3] = { -V[12], -V[13], -V[14] };
        float o[3] = { tv[0] * V[0] + tv[1] * V[1] + tv[2] * V[2], tv[0] * V[4] + tv[1] * V[5] + tv[2] * V[6],
                       tv[0] * V[8] + tv[1] * V[9] + tv[2] * V[10] };
        float dv[3] = { V[2], V[6], V[10] };
        float k = fabsf(dv[2]) > 1e-4f ? (2.4f - o[2]) / dv[2] : (zmin + zmax) * 0.5f;
        float w[3] = { o[0] + dv[0] * k, o[1] + dv[1] * k, o[2] + dv[2] * k };
        const float warm[3] = { 1.0f, 0.55f, 0.2f };
        post_note_fire(w, 0.6f, warm, 1.5f);
    }
    if (cfg.fire_light > 0) {
        int n = 0;
        float k = 1 - expf(-(dt > 0.3f ? 0.3f : dt) / 0.12f);
        float tsec = now / 1000.0f;
        for (int i = 0; i < NFIRE && n < 12; i++) {
            Fire *f = &s_fire[i];
            if (!f->used) continue;
            int seen = f->seen == G.frames + 1 || f->seen == G.frames;
            f->cur += ((seen ? f->target : 0) - f->cur) * k;
            if (!seen && f->cur < 0.02f) { f->used = 0; continue; }
            float vx = f->w[0] * V[0] + f->w[1] * V[4] + f->w[2] * V[8] + V[12], vy = f->w[0] * V[1] + f->w[1] * V[5] + f->w[2] * V[9] + V[13],
                  vz = f->w[0] * V[2] + f->w[1] * V[6] + f->w[2] * V[10] + V[14];
            if (vz < 0.5f) continue;
            float fl = 0.86f + 0.14f * sinf(tsec * 11.0f + i * 2.3f) * sinf(tsec * 17.3f + i * 1.1f);
            c.lp[n][0] = vx; c.lp[n][1] = vy; c.lp[n][2] = vz; c.lp[n][3] = 2.2f + f->rad * 3.5f;
            c.lc[n][0] = f->col[0]; c.lc[n][1] = f->col[1]; c.lc[n][2] = f->col[2];
            c.lc[n][3] = (f->cur > 1.4f ? 1.4f : f->cur) * cfg.fire_light * fl;
            n++;
        }
        c.fx1[0] = (float)n;
        c.fx1[1] = cfg.heat_shimmer;
        static int said;
        if (n && !said++) ee_log("fire light: the first fire in view");
    }
    float wr = 1 + L.warm * m, wg = 1 + L.green * m, wbv = 1 - L.warm * m;
    float wl = 0.2126f * wr + 0.7152f * wg + 0.0722f * wbv;
    c.wb[0] = wr / wl; c.wb[1] = wg / wl; c.wb[2] = wbv / wl;
    c.wb[3] = 1 + (L.sat - 1) * m;
    c.grade[0] = L.con * m;
    c.grade[1] = 1 + (L.expo - 1) * m;
    c.grade[2] = 0.82f;
    c.grade[3] = cfg.bloom * L.bloom * (s_climate == 1 ? 0.4f : 1.0f);   /* snow is bright everywhere: less glow */
    c.shade[0] = L.sr * m; c.shade[1] = L.sg * m; c.shade[2] = L.sb * m;
    c.haze[0] = L.hr; c.haze[1] = L.hg; c.haze[2] = L.hb; c.haze[3] = L.ha * 0.6f * cfg.haze;
    c.zr[0] = zmin; c.zr[1] = zmax; c.zr[2] = (float)vr.top; c.zr[3] = (float)vr.bottom;
    c.wx[0] = (float)wtype; c.wx[1] = wamt; c.wx[2] = fmodf(now / 1000.0f, 3600.0f);
    {   /* 3.9.1: low mist per age (more in the early ages and the smoky industrial ones), more in rain and snow */
        static const float mist[15] = { 0.35f, 0.55f, 0.55f, 0.50f, 0.45f, 0.60f, 0.50f, 0.40f, 0.40f, 0.55f, 0.50f, 0.45f, 0.30f, 0.25f, 0.20f };
        int e = g_epoch >= 1 && g_epoch <= 14 ? g_epoch : 0;
        float mv = mist[e] + (wtype == 2 ? 0.30f * wamt : wtype == 1 ? 0.20f * wamt : 0);
        c.wx[3] = cfg.post && !g_world_off ? mv * cfg.haze * cfg.mist : 0;
    }
    c.cam[0] = s_camx; c.cam[1] = s_camy; c.cam[2] = (float)vr.left; c.cam[3] = (float)vr.right;
    c.px[2] = (float)s_w; c.px[3] = (float)s_h;
    memcpy(c.pj, proj, 16);
    c.vq[0] = (float)vr.left; c.vq[1] = (float)vr.top; c.vq[2] = (float)(vr.right - vr.left); c.vq[3] = (float)(vr.bottom - vr.top);
    if (shadow_sun_view(c.sunv)) c.sunv[3] = 1;
    for (int k = 0; k < 3; k++) { c.r0[k] = V[k]; c.r1[k] = V[4 + k]; c.r2[k] = V[8 + k]; c.tr[k] = V[12 + k]; }
    if (G.lw_srv && cfg.water) { c.wp[0] = 1; c.wp[1] = cfg.water_amount; c.wp[2] = cfg.water_reflect; c.wp[3] = cfg.water_foam; }

    /* 1) a copy of the 3D view to read from */
    if (msaa_active())
        ID3D11DeviceContext_ResolveSubresource(x, (ID3D11Resource *)s_scene, 0, (ID3D11Resource *)G.ms_rt, 0, DXGI_FORMAT_B8G8R8A8_UNORM);
    else ID3D11DeviceContext_CopyResource(x, (ID3D11Resource *)s_scene, (ID3D11Resource *)G.rt);

    float bf[4] = { 0 };
    ID3D11DeviceContext_IASetInputLayout(x, NULL);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D11DeviceContext_VSSetShader(x, s_vs, NULL, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(x, 5, 1, &s_cb);
    ID3D11DeviceContext_PSSetConstantBuffers(x, 5, 1, &s_cb);
    ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &G.smp_linear);
    ID3D11DeviceContext_OMSetBlendState(x, G.bs_opaque, bf, 0xffffffffu);
    ID3D11DeviceContext_OMSetDepthStencilState(x, G.dss_off, 0);
    ID3D11DeviceContext_RSSetState(x, G.rs_plain);
    ID3D11DeviceContext_PSSetShaderResources(x, 1, 1, &G.lz_srv);
    ID3D11DeviceContext_PSSetShaderResources(x, 4, 1, &G.lw_srv);

    int bloom = c.grade[3] > 0.001f;
    if (bloom) {
        RECT fq = { 0, 0, s_qw, s_qh }, fs = { 0, 0, s_sw, s_sh };
        /* 2) bright parts at quarter size, 3) blurred, 4) a wider blur at a sixteenth */
        set_quad(&c, &fq, s_qw, s_qh);
        c.src[0] = 0; c.src[1] = 0; c.src[2] = (float)(s_qw * 4) / s_w; c.src[3] = (float)(s_qh * 4) / s_h;
        c.px[0] = 1.0f / s_w; c.px[1] = 1.0f / s_h;
        pass(&c, s_b_rtv[0], s_qw, s_qh, s_ps_bright, s_scene_srv);
        c.src[2] = c.src[3] = 1;
        c.px[0] = 1.0f / s_qw; c.px[1] = 0;
        pass(&c, s_b_rtv[1], s_qw, s_qh, s_ps_blur, s_b_srv[0]);
        c.px[0] = 0; c.px[1] = 1.0f / s_qh;
        pass(&c, s_b_rtv[0], s_qw, s_qh, s_ps_blur, s_b_srv[1]);
        set_quad(&c, &fs, s_sw, s_sh);
        c.src[2] = (float)(s_sw * 4) / s_qw; c.src[3] = (float)(s_sh * 4) / s_qh;
        c.px[0] = 1.0f / s_qw; c.px[1] = 1.0f / s_qh;
        pass(&c, s_b_rtv[2], s_sw, s_sh, s_ps_down, s_b_srv[0]);
        c.src[2] = c.src[3] = 1;
        for (int k = 0; k < 2; k++) {
            c.px[0] = 1.0f / s_sw; c.px[1] = 0;
            pass(&c, s_b_rtv[3], s_sw, s_sh, s_ps_blur, s_b_srv[2]);
            c.px[0] = 0; c.px[1] = 1.0f / s_sh;
            pass(&c, s_b_rtv[2], s_sw, s_sh, s_ps_blur, s_b_srv[3]);
        }
    } else {
        float zero[4] = { 0 };
        ID3D11DeviceContext_ClearRenderTargetView(x, s_b_rtv[0], zero);
        ID3D11DeviceContext_ClearRenderTargetView(x, s_b_rtv[2], zero);
    }

    /* 5) the final picture over the 3D view */
    set_quad(&c, &vr, s_w, s_h);
    c.src[0] = (float)vr.left / s_w; c.src[1] = (float)vr.top / s_h;
    c.src[2] = (float)vr.right / s_w; c.src[3] = (float)vr.bottom / s_h;
    c.px[0] = 1.0f / s_w; c.px[1] = 1.0f / s_h;
    ID3D11ShaderResourceView *srv[4] = { s_scene_srv, G.lz_srv, s_b_srv[0], s_b_srv[2] };
    ID3D11DeviceContext_PSSetShaderResources(x, 5, 1, &G.ln_srv);
    ID3D11RenderTargetView *rt = active_rtv();
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &rt, NULL);
    D3D11_VIEWPORT vp = { 0, 0, (float)s_w, (float)s_h, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)s_cb, 0, NULL, &c, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 4, srv);
    ID3D11DeviceContext_PSSetShader(x, s_ps_final, NULL, 0);
    ID3D11DeviceContext_Draw(x, 4, 0);
    ID3D11ShaderResourceView *none[6] = { NULL, NULL, NULL, NULL, NULL, NULL };
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 6, none);
    device_invalidate_rt();

    if (cfg.debug) {
        static double tm;
        static long n;
        static DWORD t1;
        tm += ee_now() - t0; n++;
        if (!t1) t1 = now;
        if (now - t1 >= 10000) {
            ee_log("world look: %.2f ms per frame, epoch %d, weather %d (%.2f), climate %d, snow %.2f, wet %.2f, fires %d", tm / n, g_epoch,
                   wtype, wamt, s_climate, s_snow, s_wet, (int)c.fx1[0]);
            tm = 0; n = 0; t1 = now;
        }
    }
}
