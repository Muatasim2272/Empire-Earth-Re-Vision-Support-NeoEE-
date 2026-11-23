/*
 * EE2K Renderer stage 2 - Direct3D 7 on Direct3D 11: IDirect3D7, IDirect3DDevice7, vertex buffers
 * and the fixed-function pipeline as shaders.
 */
#include "d3d11_backend.h"
#include <stddef.h>
#include <d3dcompiler.h>

/* ================================================================== shaders */
static const char *g_hlsl =
"struct Light { float4 dif, spc, amb, pos, dir, att, spot; };\n"
"cbuffer VSC : register(b0) {\n"
"  row_major float4x4 wvp; row_major float4x4 wv; row_major float4x4 nm; row_major float4x4 tm0; row_major float4x4 tm1;\n"
"  float4 vp, hp, mdif, mamb, mspc, memi, gamb, fogp, misc;\n"
"  int4 f0, f1, f2, tc0, tc1;\n"
"  Light L[8];\n"
"};\n"
"cbuffer PSC : register(b1) { int4 c0, a0, c1, a1; float4 tf, fogc, fogt, at; int4 pf; float4 xm; float4 pl; float4 pu; float4 wn; float4 sv; float4 sf; };\n"
"#ifdef SOFT\n"
"#if MSAA_N > 1\n"
"Texture2DMS<float, MSAA_N> ZT : register(t3);\n"
"#define ZTL(p) ZT.Load(int2(p), 0)\n"
"#else\n"
"Texture2D<float> ZT : register(t3);\n"
"#define ZTL(p) ZT.Load(int3(p, 0))\n"
"#endif\n"
"#endif\n"
"cbuffer QC : register(b2) { float4 qdst, qsrc, qcol; int4 qmode; };\n"
"Texture2D T0 : register(t0); Texture2D T1 : register(t1); Texture1D Lut : register(t2);\n"
"SamplerState S0 : register(s0); SamplerState S1 : register(s1);\n"
"struct VI { float4 p : POSITION; float3 n : NORMAL; float4 d : COLOR0; float4 s : COLOR1;\n"
"            float2 t0 : TEXCOORD0; float2 t1 : TEXCOORD1; float2 t2 : TEXCOORD2; float2 t3 : TEXCOORD3; };\n"
"struct VO { float4 p : SV_Position; float4 d : COLOR0; float4 s : COLOR1; float4 t0 : TEXCOORD0; float4 t1 : TEXCOORD1;\n"
"            float2 f : TEXCOORD2; float4 v : TEXCOORD3; float3 n : TEXCOORD4; float4 m : TEXCOORD5; float4 b : TEXCOORD6; };\n"
"float2 pick(VI i, int k) { if (k == 1) return i.t1; if (k == 2) return i.t2; if (k == 3) return i.t3; return i.t0; }\n"
"float4 texc(VI i, int4 tc, float4x4 m, float3 vpos, float3 vn) {\n"
"  float4 c;\n"
"  if (tc.y == 1) c = float4(vn, 1);\n"
"  else if (tc.y == 2) c = float4(vpos, 1);\n"
"  else if (tc.y == 3) { float3 e = normalize(vpos + float3(0, 0, 1e-6)); c = float4(e - 2 * dot(e, vn) * vn, 1); }\n"
"  else c = float4(pick(i, tc.x), 1, 0);\n"
"  if (tc.z > 0) {\n"
"    c = mul(c, m);\n"
"    if (tc.w > 0) { float q = tc.z == 2 ? c.y : (tc.z == 3 ? c.z : c.w); if (abs(q) > 1e-8) c.xy /= q; }\n"
"  }\n"
"  return c;\n"
"}\n"
"float4 msrc(int s, float4 m, float4 d, float4 sp) { if (s == 1) return d; if (s == 2) return sp; return m; }\n"
"VO vs_main(VI i) {\n"
"  VO o;\n"
"  float4 dif = i.d.zyxw, spc = i.s.zyxw;\n"
"  float3 vpos = 0, vn = 0;\n"
"  if (f0.x != 0) {\n"
"    float w = (i.p.w > 1e-20 && i.p.w < 1e20) ? 1.0 / i.p.w : 1.0;\n"
"    float x = (i.p.x + 0.5 - vp.x) / vp.z * 2 - 1;\n"
"    float y = 1 - (i.p.y + 0.5 - vp.y) / vp.w * 2;\n"
"    o.p = float4(x * w, y * w, i.p.z * w, w);\n"
"    o.d = dif; o.s = spc; o.f = float2(spc.a, w); o.v = 0; o.n = 0; o.m = 0; o.b = 0;\n"
"  } else {\n"
"    float4 P = float4(i.p.xyz, 1);\n"
/* 3.3: trees in the wind: the trunk bends with the square of the height, the leaves flutter a little */
"    if (wn.w > 0) {\n"
"      float h = max(P.z, 0), b = wn.y * h * h;\n"
"      float s1 = sin(wn.x * 1.5 + wn.z) * 0.6 + sin(wn.x * 2.7 + wn.z * 1.7) * 0.4;\n"
"      float s2 = cos(wn.x * 1.2 + wn.z * 0.8);\n"
"      float fl = sin(wn.x * 5.3 + P.x * 3.1 + P.y * 2.3 + wn.z) * 0.25;\n"
"      P.x += b * (s1 + 0.6 + fl);\n"
"      P.y += b * (s2 * 0.5 + fl * 0.7);\n"
"    }\n"
"    o.p = mul(P, wvp);\n"
"    o.p.xy += hp.xy * o.p.w;\n"
"    vpos = mul(P, wv).xyz;\n"
"    vn = mul(i.n, (float3x3)nm);\n"
"    if (f2.y != 0 && dot(vn, vn) > 1e-12) vn = normalize(vn);\n"
"    if (f0.y != 0) {\n"
"      float4 Md = msrc(f1.x, mdif, dif, spc), Ma = msrc(f1.y, mamb, dif, spc);\n"
"      float4 Ms = msrc(f1.z, mspc, dif, spc), Me = msrc(f1.w, memi, dif, spc);\n"
"      float3 accA = 0, accD = 0, accS = 0, accP = 0;\n"
"      for (int k = 0; k < 8; k++) {\n"
"        if (k < f0.z) {\n"
"          float3 Ld; float att = 1;\n"
"          if (L[k].pos.w > 2.5) { Ld = -L[k].dir.xyz; }\n"
"          else {\n"
"            float3 v = L[k].pos.xyz - vpos; float dist = length(v); Ld = v / max(dist, 1e-6);\n"
"            att = dist > L[k].dir.w ? 0 : 1 / max(L[k].att.x + L[k].att.y * dist + L[k].att.z * dist * dist, 1e-6);\n"
"            if (L[k].pos.w > 1.5) {\n"
"              float rho = dot(-Ld, L[k].dir.xyz);\n"
"              float sp = rho > L[k].spot.x ? 1 : (rho <= L[k].spot.y ? 0 :\n"
"                         pow(saturate((rho - L[k].spot.y) / max(L[k].spot.x - L[k].spot.y, 1e-6)), L[k].att.w));\n"
"              att *= sp;\n"
"            }\n"
"          }\n"
"          accA += L[k].amb.rgb * att;\n"
"          float nl = dot(vn, Ld);\n"
"          if (nl > 0) {\n"
"            accD += L[k].dif.rgb * nl * att;\n"
"            if (L[k].pos.w <= 2.5) accP += L[k].dif.rgb * nl * att;\n"
"            if (f0.w != 0) {\n"
"              float3 H = f2.x != 0 ? normalize(normalize(-vpos) + Ld) : normalize(float3(0, 0, -1) + Ld);\n"
"              float nh = dot(vn, H);\n"
"              if (nh > 0) accS += L[k].spc.rgb * pow(nh, misc.x) * att;\n"
"            }\n"
"          }\n"
"        }\n"
"      }\n"
"      o.d = float4(saturate(Me.rgb + Ma.rgb * (gamb.rgb + accA) + Md.rgb * accD), Md.a);\n"
"      o.s = float4(saturate(Ms.rgb * accS), spc.a);\n"
"      o.m = Md; o.b = float4(Me.rgb + Ma.rgb * (gamb.rgb + accA) + Md.rgb * accP, 1);\n"
"    } else { o.d = dif; o.s = spc; o.m = 0; o.b = 0; }\n"
"    float d = f2.z != 0 ? length(vpos) : abs(vpos.z);\n"
"    float fog = spc.a;\n"
"    if (fogp.w == 1) fog = exp(-fogp.z * d);\n"
"    else if (fogp.w == 2) fog = exp(-(fogp.z * d) * (fogp.z * d));\n"
"    else if (fogp.w == 3) fog = saturate((fogp.y - d) / max(fogp.y - fogp.x, 1e-6));\n"
"    o.f = float2(fog, vpos.z);\n"
"    o.v = float4(vpos, f0.y != 0 ? 1 : 0); o.n = vn;\n"
"  }\n"
"  o.t0 = texc(i, tc0, tm0, vpos, vn);\n"
"  o.t1 = texc(i, tc1, tm1, vpos, vn);\n"
"  return o;\n"
"}\n"
"float4 targ(int a, float4 cur, float4 dif, float4 spc, float4 tex) {\n"
"  int s = a & 15; float4 r = cur;\n"
"  if (s == 0) r = dif; else if (s == 2) r = tex; else if (s == 3) r = tf; else if (s == 4) r = spc;\n"
"  if ((a & 16) != 0) r = 1 - r;\n"
"  if ((a & 32) != 0) r = r.aaaa;\n"
"  return r;\n"
"}\n"
"float4 top(int o, float4 x, float4 y, float4 dif, float4 tex, float4 cur) {\n"
"  if (o == 2) return x;\n"
"  if (o == 3) return y;\n"
"  if (o == 4) return x * y;\n"
"  if (o == 5) return saturate(2 * x * y);\n"
"  if (o == 6) return saturate(4 * x * y);\n"
"  if (o == 7) return saturate(x + y);\n"
"  if (o == 8) return saturate(x + y - 0.5);\n"
"  if (o == 9) return saturate(2 * (x + y - 0.5));\n"
"  if (o == 10) return saturate(x - y);\n"
"  if (o == 11) return saturate(x + y - x * y);\n"
"  if (o == 12) return lerp(y, x, dif.a);\n"
"  if (o == 13) return lerp(y, x, tex.a);\n"
"  if (o == 14) return lerp(y, x, tf.a);\n"
"  if (o == 15) return saturate(x + y * (1 - tex.a));\n"
"  if (o == 16) return lerp(y, x, cur.a);\n"
"  if (o == 18) return saturate(float4(x.rgb + x.a * y.rgb, x.a));\n"
"  if (o == 19) return saturate(float4(x.rgb * y.rgb, x.a + y.a));\n"
"  if (o == 20) return saturate(float4(x.rgb + (1 - x.a) * y.rgb, x.a));\n"
"  if (o == 21) return saturate(float4((1 - x.rgb) * y.rgb, x.a + y.a));\n"
"  if (o == 24) { float d = saturate(4 * dot(x.rgb - 0.5, y.rgb - 0.5)); return float4(d, d, d, d); }\n"
"  return x;\n"
"}\n"
"float4 stage(int4 c, int4 a, float4 cur, float4 dif, float4 spc, float4 tex) {\n"
"  float4 rc = top(c.x, targ(c.y, cur, dif, spc, tex), targ(c.z, cur, dif, spc, tex), dif, tex, cur);\n"
"  float ra = cur.a;\n"
"  if (a.x > 1) ra = top(a.x, targ(a.y, cur, dif, spc, tex), targ(a.z, cur, dif, spc, tex), dif, tex, cur).a;\n"
"  return float4(rc.rgb, ra);\n"
"}\n"
"struct PO { float4 c : SV_Target0; float4 z : SV_Target1; float4 n : SV_Target2; float4 w : SV_Target3; };\n"
"PO ps_main(VO i) {\n"
"  float3 gn = cross(ddx(i.v.xyz), ddy(i.v.xyz));\n"
"  float3 N = i.v.w > 0.5 && dot(i.n, i.n) > 1e-10 ? i.n : gn;\n"
"  N *= rsqrt(max(dot(N, N), 1e-30));\n"
"  if (dot(N, i.v.xyz) > 0) N = -N;\n"
"  float4 dif = i.d, spc = i.s;\n"
"  float3 hl = 0;\n"
/* stage 6: the sun on lit objects worked out per pixel from the interpolated normal, plus a highlight */
"  if (pl.x > 0 && i.b.w > 0.5 && dot(i.n, i.n) > 1e-10) {\n"
"    float3 Nl = normalize(i.n), accD = 0;\n"
"    float3 E = normalize(-i.v.xyz);\n"
"    for (int k = 0; k < 8; k++) {\n"
"      if (k < f0.z && L[k].pos.w > 2.5) {\n"
"        float3 Ld = -L[k].dir.xyz;\n"
"        float nl = dot(Nl, Ld);\n"
"        accD += L[k].dif.rgb * saturate(nl);\n"
"        if (pl.y > 0 && nl > 0) hl += L[k].dif.rgb * pow(saturate(dot(Nl, normalize(E + Ld))), 18) * saturate(nl * 4);\n"
"      }\n"
"    }\n"
"    float up = dot(Nl, pu.xyz);\n"                                         /* sky light from above, darker underneath */
"    float3 base = i.b.rgb * lerp(0.82, 1.12, saturate(up * 0.5 + 0.5));\n"
"    float rim = pow(1 - saturate(dot(Nl, E)), 3) * saturate(up + 0.6) * pl.z;\n"   /* a soft rim on the edges */
"    dif = float4(saturate(base + i.m.rgb * (accD * 1.08 + rim)), i.m.a);\n"
"  }\n"
"  float4 cur = dif;\n"
"  float4 t0 = 1, t1 = 1;\n"
"  if (pf.y != 0) t0 = T0.Sample(S0, i.t0.xy);\n"
"  if (pf.z != 0) t1 = T1.Sample(S1, i.t1.xy);\n"
"  if (c0.x > 1) {\n"
"    cur = stage(c0, a0, cur, dif, spc, t0);\n"
"    if (c1.x > 1) cur = stage(c1, a1, cur, dif, spc, t1);\n"
"  }\n"
/* 3.3: terrain detail: the ground texture's brightness as a height, lit by the sun (stronger when zoomed in) */
"  if (sv.w > 0 && pf.y != 0) {\n"
"    float2 du = ddx(i.t0.xy), dv = ddy(i.t0.xy), ts;\n"
"    T0.GetDimensions(ts.x, ts.y);\n"
"    float tpp = max(length(du * ts), length(dv * ts));\n"
"    float k = sv.w * saturate(1.5 - tpp * 0.15);\n"
"    if (k > 0.01) {\n"
"      const float3 lw = float3(0.3, 0.59, 0.11);\n"
"      float2 uv = i.t0.xy;\n"   /* central differences over 3 pixels on a softer mip level: bumps, not pixel noise */
"      float hx = (dot(T0.SampleBias(S0, uv + du * 1.5, 1).rgb, lw) - dot(T0.SampleBias(S0, uv - du * 1.5, 1).rgb, lw)) / 3;\n"
"      float hy = (dot(T0.SampleBias(S0, uv + dv * 1.5, 1).rgb, lw) - dot(T0.SampleBias(S0, uv - dv * 1.5, 1).rgb, lw)) / 3;\n"
"      float h0 = 0;\n"
"      float3 px_ = ddx(i.v.xyz), py_ = ddy(i.v.xyz);\n"
"      float3 g = (hx - h0) * px_ / max(dot(px_, px_), 1e-8) + (hy - h0) * py_ / max(dot(py_, py_), 1e-8);\n"
"      float d = -0.07 * dot(g, sv.xyz) / max(dot(N, sv.xyz), 0.35);\n"   /* linear in the slope: no overall darkening */
"      cur.rgb *= 1 + k * clamp(d, -0.28, 0.28);\n"
"    }\n"
"  }\n"
"  float fwa = fwidth(cur.a);\n"
"  if (at.w > 0 && t0.a < 0.004) discard;\n"
"  if (pf.x != 0) cur.rgb = saturate(cur.rgb + spc.rgb);\n"
"  if (pl.y > 0 && at.z == 0) cur.rgb = saturate(cur.rgb + hl * pl.y * (0.35 + 0.65 * saturate(dot(t0.rgb, float3(0.3, 0.59, 0.11)) * 1.4)));\n"
"  if (at.z > 0 && xm.y > 0) {\n"            /* alpha to coverage: the cut-out edge becomes partial coverage */
"    cur.a = saturate((cur.a - at.x / 255.0) / max(fwa, 1.0 / 255) + 0.5);\n"
"    if (cur.a <= 0) discard;\n"
"  } else if (at.z > 0) {\n"
"    float a8 = floor(saturate(cur.a) * 255 + 0.5), r = at.x; int f = (int)at.y; bool ok = true;\n"
"    if (f == 1) ok = false; else if (f == 2) ok = a8 < r; else if (f == 3) ok = a8 == r;\n"
"    else if (f == 4) ok = a8 <= r; else if (f == 5) ok = a8 > r; else if (f == 6) ok = a8 != r;\n"
"    else if (f == 7) ok = a8 >= r;\n"
"    if (!ok) discard;\n"
"  }\n"
"  if (fogc.w > 0) {\n"
"    float f = i.f.x;\n"
"    if (fogc.w > 1.5) {\n"
"      float d = abs(i.f.y);\n"
"      if (fogt.w == 1) f = exp(-fogt.z * d);\n"
"      else if (fogt.w == 2) f = exp(-(fogt.z * d) * (fogt.z * d));\n"
"      else f = saturate((fogt.y - d) / max(fogt.y - fogt.x, 1e-6));\n"
"    }\n"
"    cur.rgb = lerp(fogc.rgb, cur.rgb, saturate(f));\n"
"  }\n"
"  cur.a *= xm.x;\n"
/* 3.3: soft smoke and fire: an upright sprite fades out where it meets what is behind it */
"#ifdef SOFT\n"
"  if (sf.x > 0) {\n"
"    float zs = abs(ZTL(i.p.xy)), zf = abs(i.f.y);\n"
"    if (zs > 0 && abs(dot(normalize(gn), pu.xyz)) < 0.85) {\n"
"      float k = saturate((zs - zf) / sf.y);\n"
"      cur.a *= k; if (sf.z > 0) cur.rgb *= k;\n"
"    }\n"
"  }\n"
"#endif\n"
"  float cov = pf.w == 1 ? saturate(cur.a) : (pf.w == 2 ? saturate(max(cur.r, max(cur.g, cur.b))) : (pf.w == 3 ? 1 : 0));\n"
"  if (wn.w > 0) cov = -0.5;\n"                 /* a tree (the weather pass puts snow on it) */
"  PO o; o.c = cur; o.z = float4(i.v.w > 0.5 ? -i.f.y : i.f.y, 0, 0, 0); o.n = float4(N, cov);\n"
"  o.w = float4(abs(i.f.y), saturate(cur.a), 0, 0);\n"
"  return o;\n"
"}\n"
"struct TI { float2 p : POSITION; float2 uv : TEXCOORD0; float4 c : COLOR0; };\n"
"struct TO { float4 p : SV_Position; float2 uv : TEXCOORD0; float4 c : COLOR0; };\n"
"TO vs_text(TI i) { TO o; o.p = float4(i.p.x * qsrc.x - 1, 1 + i.p.y * qsrc.y, 0, 1); o.uv = i.uv; o.c = i.c; return o; }\n"
"float4 ps_text(TO i) : SV_Target { return float4(i.c.rgb, T0.Sample(S0, i.uv).a); }\n"
"struct TP { float4 c : SV_Target0; float4 w : SV_Target1; };\n"
"TP ps_text_ct(TO i) { float4 t = T0.Sample(S0, i.uv); TP o; o.c = float4(i.c.rgb, 1); o.w = t; return o; }\n"
"Texture2D Tb : register(t3);\n"
"float lum3(float3 c) { return dot(c, float3(0.3, 0.59, 0.11)); }\n"
"float3 contrast(float3 c, float4 pos, float allow) {\n"
"  if (allow < 0.999 || lum3(c) > 0.42) return c;\n"
"  int2 p = int2(pos.xy);\n"
"  float b = lum3(Tb.Load(int3(p, 0)).rgb) + lum3(Tb.Load(int3(p + int2(6, 0), 0)).rgb) + lum3(Tb.Load(int3(p - int2(6, 0), 0)).rgb)\n"
"          + lum3(Tb.Load(int3(p + int2(0, 7), 0)).rgb) + lum3(Tb.Load(int3(p - int2(0, 7), 0)).rgb);\n"
"  float k = saturate((0.36 - b * 0.2) / 0.10);\n"
"  float mx = max(c.r, max(c.g, c.b)), mn = min(c.r, min(c.g, c.b));\n"
"  float3 lt = lerp(c / max(mx, 0.05), float3(1, 1, 1), 0.45);\n"
"  if (c.b > c.r + c.g) lt = float3(0.55, 0.78, 1.0);\n"
"  if (mx - mn < 0.16) lt = float3(0.925, 0.894, 0.824);\n"
"  return lerp(c, lt, k);\n"
"}\n"
"float4 ps_text_ac(TO i) : SV_Target { return float4(contrast(i.c.rgb, i.p, i.c.a), T0.Sample(S0, i.uv).a); }\n"
"TP ps_text_ct_ac(TO i) { float4 t = T0.Sample(S0, i.uv); TP o; o.c = float4(contrast(i.c.rgb, i.p, i.c.a), 1); o.w = t; return o; }\n"
"struct QO { float4 p : SV_Position; float2 uv : TEXCOORD0; };\n"
"QO vs_quad(uint id : SV_VertexID) {\n"
"  float2 k = float2(id & 1, id >> 1); QO o;\n"
"  o.p = float4(lerp(qdst.x, qdst.z, k.x), lerp(qdst.y, qdst.w, k.y), qmode.w != 0 ? qsrc.x : 0, 1);\n"
"  o.uv = lerp(qsrc.xy, qsrc.zw, k); return o;\n"
"}\n"
"float4 ps_quad(QO i) : SV_Target {\n"
"  if (qmode.x == 0) return qcol;\n"
"  float4 c = T0.Sample(S0, i.uv);\n"
"  if (qmode.y != 0) {\n"
"    float3 u = c.rgb * (255.0 / 256.0) + 0.5 / 256.0;\n"
"    c.rgb = float3(Lut.Sample(S1, u.r).r, Lut.Sample(S1, u.g).g, Lut.Sample(S1, u.b).b);\n"
"  }\n"
"  if (qmode.z == 0) c.a = 1;\n"
"  return c;\n"
"}\n";

typedef HRESULT (WINAPI *compile_fn)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO *, ID3DInclude *, LPCSTR, LPCSTR,
                                     UINT, UINT, ID3DBlob **, ID3DBlob **);
static compile_fn g_compile;

ID3DBlob *ee_compile(const char *src, const char *entry, const char *target)
{
    ID3DBlob *code = NULL, *err = NULL;
    if (!g_compile) return NULL;
    HRESULT hr = g_compile(src, strlen(src), "ee2k_ffp", NULL, NULL, entry, target,
                           D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &err);
    if (FAILED(hr)) {
        ee_log("shader %s failed: %s", entry, err ? (const char *)ID3D10Blob_GetBufferPointer(err) : "?");
        SAFE_RELEASE(err);
        return NULL;
    }
    SAFE_RELEASE(err);
    return code;
}
static ID3DBlob *compile(const char *entry, const char *target) { return ee_compile(g_hlsl, entry, target); }

static ID3D11VertexShader *g_vs_text;
static ID3D11PixelShader *g_ps_text, *g_ps_text_ct, *g_ps_text_ac, *g_ps_text_ct_ac;
static ID3D11Texture2D *g_text_bg;
static ID3D11ShaderResourceView *g_text_bg_srv;
static int g_text_bg_w, g_text_bg_h;
static ID3D11InputLayout *g_il_text;
static ID3D11BlendState *g_bs_text_ct;

typedef struct { float dif[4], spc[4], amb[4], pos[4], dir[4], att[4], spot[4]; } CLight;
typedef struct {
    float wvp[16], wv[16], nm[16], tm0[16], tm1[16];
    float vp[4], hp[4], mdif[4], mamb[4], mspc[4], memi[4], gamb[4], fogp[4], misc[4];
    int f0[4], f1[4], f2[4], tc0[4], tc1[4];
    CLight L[8];
} VSC;
typedef struct { int c0[4], a0[4], c1[4], a1[4]; float tf[4], fogc[4], fogt[4], at[4]; int pf[4]; float xm[4]; float pl[4]; float pu[4]; float wn[4], sv[4], sf[4]; } PSC;
typedef struct { float dst[4], src[4], col[4]; int mode[4]; } QC;

#define RING_VB_BYTES (32u << 20)
#define RING_IB_BYTES (8u << 20)

static ID3D11Buffer *make_cb(UINT size)
{
    D3D11_BUFFER_DESC bd = { size, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    ID3D11Buffer *b = NULL;
    ID3D11Device_CreateBuffer(G.dev, &bd, NULL, &b);
    return b;
}

int device_shaders_init(void)
{
    HMODULE dc = LoadLibraryA("d3dcompiler_47.dll");
    if (!dc) dc = LoadLibraryA("d3dcompiler_46.dll");
    if (!dc) dc = LoadLibraryA("d3dcompiler_43.dll");
    g_compile = dc ? (compile_fn)GetProcAddress(dc, "D3DCompile") : NULL;
    if (!g_compile) { ee_log("d3dcompiler_47.dll not found"); return 0; }
    ID3DBlob *vs = compile("vs_main", "vs_4_0"), *ps = compile("ps_main", "ps_4_0");
    ID3DBlob *vq = compile("vs_quad", "vs_4_0"), *pq = compile("ps_quad", "ps_4_0");
    int ok = vs && ps && vq && pq;
    if (ok) {
        ok = SUCCEEDED(ID3D11Device_CreateVertexShader(G.dev, ID3D10Blob_GetBufferPointer(vs), ID3D10Blob_GetBufferSize(vs), NULL, &G.vs)) &&
             SUCCEEDED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(ps), ID3D10Blob_GetBufferSize(ps), NULL, &G.ps)) &&
             SUCCEEDED(ID3D11Device_CreateVertexShader(G.dev, ID3D10Blob_GetBufferPointer(vq), ID3D10Blob_GetBufferSize(vq), NULL, &G.vs_quad)) &&
             SUCCEEDED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(pq), ID3D10Blob_GetBufferSize(pq), NULL, &G.ps_quad));
    }
    if (ok) {
        D3D11_INPUT_ELEMENT_DESC el[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(CVert, pos), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(CVert, nrm), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(CVert, diff), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "COLOR", 1, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(CVert, spec), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(CVert, tex[0]), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(CVert, tex[1]), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 2, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(CVert, tex[2]), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 3, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(CVert, tex[3]), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        ok = SUCCEEDED(ID3D11Device_CreateInputLayout(G.dev, el, 8, ID3D10Blob_GetBufferPointer(vs), ID3D10Blob_GetBufferSize(vs), &G.il));
    }
    SAFE_RELEASE(vs); SAFE_RELEASE(ps); SAFE_RELEASE(vq); SAFE_RELEASE(pq);
    if (!ok) return 0;
    {   /* stage 4: text shaders (optional - text falls back to the GDI pixel path without them) */
        ID3DBlob *vt = compile("vs_text", "vs_4_0"), *pt = compile("ps_text", "ps_4_0"), *pc = compile("ps_text_ct", "ps_4_0");
        if (vt && pt) {
            D3D11_INPUT_ELEMENT_DESC te[] = {
                { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
                { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
                { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 },
            };
            if (FAILED(ID3D11Device_CreateVertexShader(G.dev, ID3D10Blob_GetBufferPointer(vt), ID3D10Blob_GetBufferSize(vt), NULL, &g_vs_text)) ||
                FAILED(ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(pt), ID3D10Blob_GetBufferSize(pt), NULL, &g_ps_text)) ||
                FAILED(ID3D11Device_CreateInputLayout(G.dev, te, 3, ID3D10Blob_GetBufferPointer(vt), ID3D10Blob_GetBufferSize(vt), &g_il_text)))
                g_vs_text = NULL;
            if (pc) ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(pc), ID3D10Blob_GetBufferSize(pc), NULL, &g_ps_text_ct);
            ID3DBlob *pa = compile("ps_text_ac", "ps_4_0"), *pca = compile("ps_text_ct_ac", "ps_4_0");
            if (pa) ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(pa), ID3D10Blob_GetBufferSize(pa), NULL, &g_ps_text_ac);
            if (pca) ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(pca), ID3D10Blob_GetBufferSize(pca), NULL, &g_ps_text_ct_ac);
            if (!g_ps_text_ac) ee_log("text contrast shader unavailable");
            SAFE_RELEASE(pa); SAFE_RELEASE(pca);
        }
        SAFE_RELEASE(vt); SAFE_RELEASE(pt); SAFE_RELEASE(pc);
        if (!g_vs_text) { ee_log("text shaders unavailable: original text path"); cfg.text_mode = 0; }
        else {
            D3D11_BLEND_DESC tb;
            memset(&tb, 0, sizeof tb);
            tb.RenderTarget[0].BlendEnable = TRUE;
            tb.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC1_COLOR;
            tb.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC1_COLOR;
            tb.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
            tb.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
            tb.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
            tb.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
            tb.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
            if (!g_ps_text_ct || FAILED(ID3D11Device_CreateBlendState(G.dev, &tb, &g_bs_text_ct))) {
                if (cfg.text_mode == 2) { ee_log("ClearType text needs dual-source blending: using smooth text"); cfg.text_mode = 1; }
            }
        }
    }
    G.vcb = make_cb(sizeof(VSC));
    G.pcb = make_cb(sizeof(PSC));
    G.qcb = make_cb(sizeof(QC));
    D3D11_BUFFER_DESC vb = { RING_VB_BYTES, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
    D3D11_BUFFER_DESC ib = { RING_IB_BYTES, D3D11_USAGE_DYNAMIC, D3D11_BIND_INDEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
    ID3D11Device_CreateBuffer(G.dev, &vb, NULL, &G.ring_vb);
    ID3D11Device_CreateBuffer(G.dev, &ib, NULL, &G.ring_ib);
    D3D11_SAMPLER_DESC sd;
    memset(&sd, 0, sizeof sd);
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    ID3D11Device_CreateSamplerState(G.dev, &sd, &G.smp_linear);
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    ID3D11Device_CreateSamplerState(G.dev, &sd, &G.smp_point);
    D3D11_BLEND_DESC bd;
    memset(&bd, 0, sizeof bd);
    bd.RenderTarget[0].SrcBlend = bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlend = bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    bd.RenderTarget[0].BlendOp = bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ID3D11Device_CreateBlendState(G.dev, &bd, &G.bs_opaque);
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    ID3D11Device_CreateBlendState(G.dev, &bd, &G.bs_alpha);
    D3D11_DEPTH_STENCIL_DESC dsd;
    memset(&dsd, 0, sizeof dsd);
    dsd.DepthFunc = D3D11_COMPARISON_ALWAYS;
    ID3D11Device_CreateDepthStencilState(G.dev, &dsd, &G.dss_off);
    D3D11_RASTERIZER_DESC rd;
    memset(&rd, 0, sizeof rd);
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    ID3D11Device_CreateRasterizerState(G.dev, &rd, &G.rs_plain);
    return G.vcb && G.pcb && G.qcb && G.ring_vb && G.ring_ib && G.smp_linear && G.bs_opaque && G.dss_off && G.rs_plain;
}

/* ================================================================== state object caches */
typedef struct { DWORD key[4]; void *obj; } CacheEnt;
typedef struct { CacheEnt e[256]; int n; } Cache;
static Cache c_blend, c_depth, c_rast, c_samp;

static void *cache_find(Cache *c, const DWORD *k)
{
    for (int i = 0; i < c->n; i++)
        if (!memcmp(c->e[i].key, k, sizeof c->e[i].key)) return c->e[i].obj;
    return NULL;
}
static void cache_put(Cache *c, const DWORD *k, void *o)
{
    if (c->n == 256) {                        /* full: drop everything, objects stay alive until replaced */
        for (int i = 0; i < c->n; i++) IUnknown_Release((IUnknown *)c->e[i].obj);
        c->n = 0;
    }
    memcpy(c->e[c->n].key, k, sizeof c->e[c->n].key);
    c->e[c->n].obj = o;
    c->n++;
}

/* ================================================================== device */
#define MAX_LIGHTS 64
#define MAX_SB 256

typedef struct {
    int used;
    BYTE rs_mask[256], tss_mask[8][32], tr_mask[24], tex_mask[8];
    int vp_set, mat_set;
    DWORD rs[256], tss[8][32];
    D3DMATRIX tr[24];
    Surf *tex[8];
    D3DVIEWPORT7 vp;
    D3DMATERIAL7 mat;
} SBlock;

struct Dev {
    IDirect3DDevice7Vtbl *lpVtbl;
    LONG ref;
    DDraw *dd;
    Surf *rt;
    DWORD rs[256];
    DWORD tss[8][32];
    D3DMATRIX tr[24];         /* 0 world, 1 view, 2 projection, 16.. texture 0..7 (index = 16 + stage) */
    D3DVIEWPORT7 vp;
    D3DMATERIAL7 mat;
    D3DLIGHT7 light[MAX_LIGHTS];
    BYTE light_on[MAX_LIGHTS], light_set[MAX_LIGHTS];
    Surf *tex[8];
    int vs_dirty, ps_dirty;
    int in_scene;
    SBlock *sb[MAX_SB];
    int recording;
    SBlock *rec;
    /* last bound D3D11 objects */
    void *cur_blend, *cur_depth, *cur_rast, *cur_samp[2];
    int cur_soft;
    UINT cur_stencil_ref;
    int last_rhw;
    D3D11_VIEWPORT cur_vp;
    float alpha_mul;          /* stage 3: this draw's alpha is scaled (the game's blob shadows) */
};

static Dev *g_dev;           /* the live device (for invalidation after present / blits) */
int g_nodepth;
static int g_rebind = 1;

void device_invalidate_rt(void)
{
    g_rebind = 1;
}

static Dev *dev_from(IDirect3DDevice7 *p) { return (Dev *)p; }

static inline float fbits(DWORD v) { float f; memcpy(&f, &v, 4); return f; }

static void mat_mul(const D3DMATRIX *a, const D3DMATRIX *b, D3DMATRIX *o)
{
    const float *A = &a->_11, *B = &b->_11;
    float R[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            R[i * 4 + j] = A[i * 4] * B[j] + A[i * 4 + 1] * B[4 + j] + A[i * 4 + 2] * B[8 + j] + A[i * 4 + 3] * B[12 + j];
    memcpy(&o->_11, R, sizeof R);
}

static void identity(D3DMATRIX *m)
{
    memset(m, 0, sizeof *m);
    m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
}

static void normal_matrix(const D3DMATRIX *wv, float *out16)
{
    /* inverse transpose of the upper 3x3 */
    float a = wv->_11, b = wv->_12, c = wv->_13, d = wv->_21, e = wv->_22, f = wv->_23, g = wv->_31, h = wv->_32, i = wv->_33;
    float A = e * i - f * h, B = -(d * i - f * g), C = d * h - e * g;
    float D = -(b * i - c * h), E = a * i - c * g, F = -(a * h - b * g);
    float Gx = b * f - c * e, H = -(a * f - c * d), I = a * e - b * d;
    float det = a * A + b * B + c * C;
    float s = fabsf(det) > 1e-20f ? 1.0f / det : 1.0f;
    float m[16] = { A * s, B * s, C * s, 0, D * s, E * s, F * s, 0, Gx * s, H * s, I * s, 0, 0, 0, 0, 1 };
    memcpy(out16, m, sizeof m);
}

static void color4(DWORD c, float *o)
{
    o[0] = ((c >> 16) & 255) / 255.f; o[1] = ((c >> 8) & 255) / 255.f; o[2] = (c & 255) / 255.f; o[3] = (c >> 24) / 255.f;
}

static void set_defaults(Dev *d)
{
    memset(d->rs, 0, sizeof d->rs);
    d->rs[D3DRENDERSTATE_ZENABLE] = d->rt && d->rt->zbuf ? D3DZB_TRUE : D3DZB_FALSE;
    d->rs[D3DRENDERSTATE_FILLMODE] = D3DFILL_SOLID;
    d->rs[D3DRENDERSTATE_SHADEMODE] = D3DSHADE_GOURAUD;
    d->rs[D3DRENDERSTATE_ZWRITEENABLE] = TRUE;
    d->rs[D3DRENDERSTATE_SRCBLEND] = D3DBLEND_ONE;
    d->rs[D3DRENDERSTATE_DESTBLEND] = D3DBLEND_ZERO;
    d->rs[D3DRENDERSTATE_CULLMODE] = D3DCULL_CCW;
    d->rs[D3DRENDERSTATE_ZFUNC] = D3DCMP_LESSEQUAL;
    d->rs[D3DRENDERSTATE_ALPHAFUNC] = D3DCMP_ALWAYS;
    d->rs[D3DRENDERSTATE_FOGEND] = 0x3f800000;
    d->rs[D3DRENDERSTATE_FOGDENSITY] = 0x3f800000;
    d->rs[D3DRENDERSTATE_STENCILFAIL] = d->rs[D3DRENDERSTATE_STENCILZFAIL] = d->rs[D3DRENDERSTATE_STENCILPASS] = D3DSTENCILOP_KEEP;
    d->rs[D3DRENDERSTATE_STENCILFUNC] = D3DCMP_ALWAYS;
    d->rs[D3DRENDERSTATE_STENCILMASK] = d->rs[D3DRENDERSTATE_STENCILWRITEMASK] = 0xffffffffu;
    d->rs[D3DRENDERSTATE_TEXTUREFACTOR] = 0xffffffffu;
    d->rs[D3DRENDERSTATE_CLIPPING] = TRUE;
    d->rs[D3DRENDERSTATE_LIGHTING] = TRUE;
    d->rs[D3DRENDERSTATE_COLORVERTEX] = TRUE;
    d->rs[D3DRENDERSTATE_LOCALVIEWER] = TRUE;
    d->rs[D3DRENDERSTATE_DIFFUSEMATERIALSOURCE] = D3DMCS_COLOR1;
    d->rs[D3DRENDERSTATE_SPECULARMATERIALSOURCE] = D3DMCS_COLOR2;
    d->rs[D3DRENDERSTATE_DITHERENABLE] = TRUE;
    d->rs[D3DRENDERSTATE_TEXTUREPERSPECTIVE] = TRUE;
    for (int s = 0; s < 8; s++) {
        DWORD *t = d->tss[s];
        memset(t, 0, sizeof d->tss[s]);
        t[D3DTSS_COLOROP] = s ? D3DTOP_DISABLE : D3DTOP_MODULATE;
        t[D3DTSS_COLORARG1] = D3DTA_TEXTURE;
        t[D3DTSS_COLORARG2] = D3DTA_CURRENT;
        t[D3DTSS_ALPHAOP] = s ? D3DTOP_DISABLE : D3DTOP_SELECTARG1;
        t[D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
        t[D3DTSS_ALPHAARG2] = D3DTA_CURRENT;
        t[D3DTSS_TEXCOORDINDEX] = (DWORD)s;
        t[D3DTSS_ADDRESS] = t[D3DTSS_ADDRESSU] = t[D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
        t[D3DTSS_MAGFILTER] = D3DTFG_POINT;
        t[D3DTSS_MINFILTER] = D3DTFN_POINT;
        t[D3DTSS_MIPFILTER] = D3DTFP_NONE;
        t[D3DTSS_MAXANISOTROPY] = 1;
    }
    for (int i = 0; i < 24; i++) identity(&d->tr[i]);
    memset(&d->mat, 0, sizeof d->mat);
    d->vp.dwX = d->vp.dwY = 0;
    d->vp.dwWidth = (DWORD)G.rt_w; d->vp.dwHeight = (DWORD)G.rt_h;
    d->vp.dvMinZ = 0; d->vp.dvMaxZ = 1;
    d->vs_dirty = d->ps_dirty = 1;
}

/* ---- D3D11 state from the D3D7 render states */
static D3D11_BLEND blend_of(DWORD b, int alpha)
{
    switch (b) {
    case D3DBLEND_ZERO: return D3D11_BLEND_ZERO;
    case D3DBLEND_ONE: return D3D11_BLEND_ONE;
    case D3DBLEND_SRCCOLOR: return alpha ? D3D11_BLEND_SRC_ALPHA : D3D11_BLEND_SRC_COLOR;
    case D3DBLEND_INVSRCCOLOR: return alpha ? D3D11_BLEND_INV_SRC_ALPHA : D3D11_BLEND_INV_SRC_COLOR;
    case D3DBLEND_SRCALPHA: return D3D11_BLEND_SRC_ALPHA;
    case D3DBLEND_INVSRCALPHA: return D3D11_BLEND_INV_SRC_ALPHA;
    case D3DBLEND_DESTALPHA: return D3D11_BLEND_DEST_ALPHA;
    case D3DBLEND_INVDESTALPHA: return D3D11_BLEND_INV_DEST_ALPHA;
    case D3DBLEND_DESTCOLOR: return alpha ? D3D11_BLEND_DEST_ALPHA : D3D11_BLEND_DEST_COLOR;
    case D3DBLEND_INVDESTCOLOR: return alpha ? D3D11_BLEND_INV_DEST_ALPHA : D3D11_BLEND_INV_DEST_COLOR;
    case D3DBLEND_SRCALPHASAT: return alpha ? D3D11_BLEND_ONE : D3D11_BLEND_SRC_ALPHA_SAT;
    default: return D3D11_BLEND_ONE;
    }
}

/* lz: a depth-writing 3D draw (writes depth + normal targets); cov: a 3D overlay drawn without
   depth (icons, effects, selection marks) - it only raises the coverage in the normal target's alpha */
static void *get_blend(Dev *d, int lz, int cov, int a2c, int water)
{
    DWORD en = d->rs[D3DRENDERSTATE_ALPHABLENDENABLE] ? 1 : 0;
    DWORD src = d->rs[D3DRENDERSTATE_SRCBLEND], dst = d->rs[D3DRENDERSTATE_DESTBLEND];
    if (src == D3DBLEND_BOTHSRCALPHA) { src = D3DBLEND_SRCALPHA; dst = D3DBLEND_INVSRCALPHA; }
    else if (src == D3DBLEND_BOTHINVSRCALPHA) { src = D3DBLEND_INVSRCALPHA; dst = D3DBLEND_SRCALPHA; }
    DWORD key[4] = { en, en ? src : 0, en ? dst : 0, (DWORD)lz | (G.lz_rtv ? 2u : 0u) | (cov ? 4u : 0u) | (a2c ? 8u : 0u) |
                     (water ? 16u : 0u) | (G.lw_rtv ? 32u : 0u) };
    void *o = cache_find(&c_blend, key);
    if (o) return o;
    D3D11_BLEND_DESC bd;
    memset(&bd, 0, sizeof bd);
    D3D11_RENDER_TARGET_BLEND_DESC *t = &bd.RenderTarget[0];
    bd.AlphaToCoverageEnable = a2c ? TRUE : FALSE;
    t->BlendEnable = en;
    t->SrcBlend = blend_of(src, 0); t->DestBlend = blend_of(dst, 0);
    t->SrcBlendAlpha = blend_of(src, 1); t->DestBlendAlpha = blend_of(dst, 1);
    t->BlendOp = t->BlendOpAlpha = D3D11_BLEND_OP_ADD;
    t->RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    if (G.lz_rtv) {                           /* stage 3: target 1 takes the linear depth of depth-writing 3D draws */
        D3D11_RENDER_TARGET_BLEND_DESC *z = &bd.RenderTarget[1];
        bd.IndependentBlendEnable = TRUE;
        z->BlendEnable = FALSE;
        z->SrcBlend = z->SrcBlendAlpha = D3D11_BLEND_ONE;
        z->DestBlend = z->DestBlendAlpha = D3D11_BLEND_ZERO;
        z->BlendOp = z->BlendOpAlpha = D3D11_BLEND_OP_ADD;
        z->RenderTargetWriteMask = lz ? D3D11_COLOR_WRITE_ENABLE_RED : 0;
        D3D11_RENDER_TARGET_BLEND_DESC *n = &bd.RenderTarget[2];   /* target 2: surface normal + overlay coverage */
        *n = *z;
        n->RenderTargetWriteMask = lz ? D3D11_COLOR_WRITE_ENABLE_ALL : 0;
        if (cov && !lz) {
            n->BlendEnable = TRUE;
            n->SrcBlendAlpha = n->DestBlendAlpha = D3D11_BLEND_ONE;
            n->BlendOpAlpha = D3D11_BLEND_OP_MAX;
            n->RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALPHA;
        }
        D3D11_RENDER_TARGET_BLEND_DESC *w = &bd.RenderTarget[3];  /* stage 6: target 3, the water surface's depth */
        *w = *z;
        w->RenderTargetWriteMask = water ? D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN : 0;
    }
    ID3D11BlendState *s = NULL;
    if (FAILED(ID3D11Device_CreateBlendState(G.dev, &bd, &s))) return G.bs_opaque;
    cache_put(&c_blend, key, s);
    return s;
}

static void *get_depth(Dev *d)
{
    int has_z = d->rt && d->rt->zbuf;
    DWORD ze = has_z && d->rs[D3DRENDERSTATE_ZENABLE] ? 1 : 0;
    if (g_nodepth) ze = 0;
    DWORD se = has_z && d->rs[D3DRENDERSTATE_STENCILENABLE] ? 1 : 0;
    DWORD key[4] = { ze | (d->rs[D3DRENDERSTATE_ZWRITEENABLE] ? 2 : 0) | (d->rs[D3DRENDERSTATE_ZFUNC] << 2) | (se << 8),
                     se ? (d->rs[D3DRENDERSTATE_STENCILFAIL] | d->rs[D3DRENDERSTATE_STENCILZFAIL] << 4 |
                           d->rs[D3DRENDERSTATE_STENCILPASS] << 8 | d->rs[D3DRENDERSTATE_STENCILFUNC] << 12) : 0,
                     se ? d->rs[D3DRENDERSTATE_STENCILMASK] & 0xff : 0, se ? d->rs[D3DRENDERSTATE_STENCILWRITEMASK] & 0xff : 0 };
    void *o = cache_find(&c_depth, key);
    if (o) return o;
    D3D11_DEPTH_STENCIL_DESC ds;
    memset(&ds, 0, sizeof ds);
    ds.DepthEnable = ze;
    ds.DepthWriteMask = ze && d->rs[D3DRENDERSTATE_ZWRITEENABLE] ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
    DWORD zf = d->rs[D3DRENDERSTATE_ZFUNC];
    ds.DepthFunc = zf >= 1 && zf <= 8 ? (D3D11_COMPARISON_FUNC)zf : D3D11_COMPARISON_LESS_EQUAL;
    ds.StencilEnable = se;
    ds.StencilReadMask = (UINT8)(d->rs[D3DRENDERSTATE_STENCILMASK] & 0xff);
    ds.StencilWriteMask = (UINT8)(d->rs[D3DRENDERSTATE_STENCILWRITEMASK] & 0xff);
    D3D11_DEPTH_STENCILOP_DESC op;
    #define SOP(v) ((v) >= 1 && (v) <= 8 ? (D3D11_STENCIL_OP)(v) : D3D11_STENCIL_OP_KEEP)
    op.StencilFailOp = SOP(d->rs[D3DRENDERSTATE_STENCILFAIL]);
    op.StencilDepthFailOp = SOP(d->rs[D3DRENDERSTATE_STENCILZFAIL]);
    op.StencilPassOp = SOP(d->rs[D3DRENDERSTATE_STENCILPASS]);
    DWORD sf = d->rs[D3DRENDERSTATE_STENCILFUNC];
    op.StencilFunc = sf >= 1 && sf <= 8 ? (D3D11_COMPARISON_FUNC)sf : D3D11_COMPARISON_ALWAYS;
    ds.FrontFace = ds.BackFace = op;
    ID3D11DepthStencilState *s = NULL;
    if (FAILED(ID3D11Device_CreateDepthStencilState(G.dev, &ds, &s))) return G.dss_off;
    cache_put(&c_depth, key, s);
    return s;
}

static void *get_rast(Dev *d)
{
    DWORD cull = d->rs[D3DRENDERSTATE_CULLMODE], fill = d->rs[D3DRENDERSTATE_FILLMODE], zb = d->rs[D3DRENDERSTATE_ZBIAS];
    DWORD key[4] = { cull, fill, zb, 0 };
    void *o = cache_find(&c_rast, key);
    if (o) return o;
    D3D11_RASTERIZER_DESC rd;
    memset(&rd, 0, sizeof rd);
    rd.FillMode = fill == D3DFILL_WIREFRAME || fill == D3DFILL_POINT ? D3D11_FILL_WIREFRAME : D3D11_FILL_SOLID;
    rd.CullMode = cull == D3DCULL_CW ? D3D11_CULL_FRONT : cull == D3DCULL_CCW ? D3D11_CULL_BACK : D3D11_CULL_NONE;
    rd.DepthBias = -(INT)zb * 2048;
    rd.SlopeScaledDepthBias = -(float)zb * 0.5f;
    rd.DepthClipEnable = TRUE;
    ID3D11RasterizerState *s = NULL;
    if (FAILED(ID3D11Device_CreateRasterizerState(G.dev, &rd, &s))) return G.rs_plain;
    cache_put(&c_rast, key, s);
    return s;
}

static void *get_sampler(Dev *d, int st)
{
    DWORD *t = d->tss[st];
    DWORD mag = t[D3DTSS_MAGFILTER], min = t[D3DTSS_MINFILTER], mip = t[D3DTSS_MIPFILTER];
    int aniso = 0;
    if (cfg.anisotropy > 1 && (min == D3DTFN_LINEAR || min == D3DTFN_ANISOTROPIC)) aniso = cfg.anisotropy;
    else if (min == D3DTFN_ANISOTROPIC || mag == D3DTFG_ANISOTROPIC) aniso = t[D3DTSS_MAXANISOTROPY] > 1 ? (int)t[D3DTSS_MAXANISOTROPY] : 2;
    if (cfg.trilinear && mip == D3DTFP_POINT) mip = D3DTFP_LINEAR;
    float bias = fbits(t[D3DTSS_MIPMAPLODBIAS]) + (mip != D3DTFP_NONE ? cfg.lod_bias : 0.0f);
    DWORD bb;
    memcpy(&bb, &bias, 4);
    DWORD key[4] = { mag | min << 4 | mip << 8 | (DWORD)aniso << 12 | t[D3DTSS_MAXMIPLEVEL] << 20,
                     t[D3DTSS_ADDRESSU] | t[D3DTSS_ADDRESSV] << 4, bb, t[D3DTSS_BORDERCOLOR] };
    void *o = cache_find(&c_samp, key);
    if (o) return o;
    D3D11_SAMPLER_DESC sd;
    memset(&sd, 0, sizeof sd);
    int lmin = min != D3DTFN_POINT, lmag = mag != D3DTFG_POINT, lmip = mip == D3DTFP_LINEAR;
    sd.Filter = aniso > 1 ? D3D11_FILTER_ANISOTROPIC : (D3D11_FILTER)((lmin << 4) | (lmag << 2) | lmip);
    sd.MaxAnisotropy = aniso > 1 ? (UINT)(aniso > 16 ? 16 : aniso) : 1;
    #define ADR(v) ((v) >= 1 && (v) <= 4 ? (D3D11_TEXTURE_ADDRESS_MODE)(v) : D3D11_TEXTURE_ADDRESS_WRAP)
    sd.AddressU = ADR(t[D3DTSS_ADDRESSU]);
    sd.AddressV = ADR(t[D3DTSS_ADDRESSV]);
    sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MipLODBias = bias;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    color4(t[D3DTSS_BORDERCOLOR], sd.BorderColor);
    sd.MinLOD = (float)t[D3DTSS_MAXMIPLEVEL];
    sd.MaxLOD = mip == D3DTFP_NONE ? sd.MinLOD : D3D11_FLOAT32_MAX;
    ID3D11SamplerState *s = NULL;
    if (FAILED(ID3D11Device_CreateSamplerState(G.dev, &sd, &s))) return G.smp_linear;
    cache_put(&c_samp, key, s);
    return s;
}

/* ---- constant buffers */
static int fvf_has(DWORD fvf, DWORD bit) { return (fvf & bit) != 0; }

static void update_vs(Dev *d, DWORD fvf)
{
    VSC c;
    memset(&c, 0, sizeof c);
    int rhw = (fvf & D3DFVF_POSITION_MASK) == D3DFVF_XYZRHW;
    D3DMATRIX wv, wvp;
    mat_mul(&d->tr[0], &d->tr[1], &wv);
    mat_mul(&wv, &d->tr[2], &wvp);
    memcpy(c.wvp, &wvp._11, 64);
    memcpy(c.wv, &wv._11, 64);
    normal_matrix(&wv, c.nm);
    memcpy(c.tm0, &d->tr[16]._11, 64);
    memcpy(c.tm1, &d->tr[17]._11, 64);
    c.vp[0] = (float)d->vp.dwX; c.vp[1] = (float)d->vp.dwY;
    c.vp[2] = d->vp.dwWidth ? (float)d->vp.dwWidth : 1.0f; c.vp[3] = d->vp.dwHeight ? (float)d->vp.dwHeight : 1.0f;
    c.hp[0] = 1.0f / c.vp[2]; c.hp[1] = -1.0f / c.vp[3];
    memcpy(c.mdif, &d->mat.diffuse, 16);
    memcpy(c.mamb, &d->mat.ambient, 16);
    memcpy(c.mspc, &d->mat.specular, 16);
    memcpy(c.memi, &d->mat.emissive, 16);
    color4(d->rs[D3DRENDERSTATE_AMBIENT], c.gamb);
    if (cfg.ambient != 1.0f) for (int k = 0; k < 3; k++) c.gamb[k] *= cfg.ambient;
    int fog = d->rs[D3DRENDERSTATE_FOGENABLE] && !d->rs[D3DRENDERSTATE_FOGTABLEMODE];
    c.fogp[0] = fbits(d->rs[D3DRENDERSTATE_FOGSTART]);
    c.fogp[1] = fbits(d->rs[D3DRENDERSTATE_FOGEND]);
    c.fogp[2] = fbits(d->rs[D3DRENDERSTATE_FOGDENSITY]);
    c.fogp[3] = fog ? (float)d->rs[D3DRENDERSTATE_FOGVERTEXMODE] : 0.0f;
    c.misc[0] = d->mat.power > 0 ? d->mat.power : 1.0f;
    int lighting = !rhw && d->rs[D3DRENDERSTATE_LIGHTING];
    int spec = d->rs[D3DRENDERSTATE_SPECULARENABLE] != 0;
    c.f0[0] = rhw; c.f0[1] = lighting; c.f0[3] = spec;
    int cv = d->rs[D3DRENDERSTATE_COLORVERTEX] != 0;
    int hd = fvf_has(fvf, D3DFVF_DIFFUSE), hs = fvf_has(fvf, D3DFVF_SPECULAR);
    DWORD srcs[4] = { d->rs[D3DRENDERSTATE_DIFFUSEMATERIALSOURCE], d->rs[D3DRENDERSTATE_AMBIENTMATERIALSOURCE],
                      d->rs[D3DRENDERSTATE_SPECULARMATERIALSOURCE], d->rs[D3DRENDERSTATE_EMISSIVEMATERIALSOURCE] };
    for (int k = 0; k < 4; k++) {
        DWORD s = cv ? srcs[k] : D3DMCS_MATERIAL;
        if ((s == D3DMCS_COLOR1 && !hd) || (s == D3DMCS_COLOR2 && !hs)) s = D3DMCS_MATERIAL;
        c.f1[k] = (int)s;
    }
    c.f2[0] = d->rs[D3DRENDERSTATE_LOCALVIEWER] != 0;
    c.f2[1] = d->rs[D3DRENDERSTATE_NORMALIZENORMALS] != 0;
    c.f2[2] = d->rs[D3DRENDERSTATE_RANGEFOGENABLE] != 0;
    for (int st = 0; st < 2; st++) {
        int *tc = st ? c.tc1 : c.tc0;
        DWORD tci = d->tss[st][D3DTSS_TEXCOORDINDEX], ttf = d->tss[st][D3DTSS_TEXTURETRANSFORMFLAGS];
        tc[0] = (int)(tci & 3);
        tc[1] = (int)((tci >> 16) & 3);
        tc[2] = (int)(ttf & 0xff);
        tc[3] = (ttf & D3DTTFF_PROJECTED) != 0;
    }
    int n = 0;
    if (lighting) {
        const D3DMATRIX *V = &d->tr[1];
        for (int i = 0; i < MAX_LIGHTS && n < 8; i++) {
            if (!d->light_on[i]) continue;
            const D3DLIGHT7 *l = &d->light[i];
            CLight *o = &c.L[n++];
            float sun = l->dltType == D3DLIGHT_DIRECTIONAL ? cfg.sun : 1.0f;
            o->dif[0] = l->dcvDiffuse.r * sun; o->dif[1] = l->dcvDiffuse.g * sun; o->dif[2] = l->dcvDiffuse.b * sun; o->dif[3] = l->dcvDiffuse.a;
            if (cfg.specular && l->dltType == D3DLIGHT_DIRECTIONAL) {
                o->spc[0] = o->dif[0] * 0.6f; o->spc[1] = o->dif[1] * 0.6f; o->spc[2] = o->dif[2] * 0.6f;
            } else { o->spc[0] = l->dcvSpecular.r; o->spc[1] = l->dcvSpecular.g; o->spc[2] = l->dcvSpecular.b; }
            o->amb[0] = l->dcvAmbient.r; o->amb[1] = l->dcvAmbient.g; o->amb[2] = l->dcvAmbient.b;
            float px = l->dvPosition.x, py = l->dvPosition.y, pz = l->dvPosition.z;
            o->pos[0] = px * V->_11 + py * V->_21 + pz * V->_31 + V->_41;
            o->pos[1] = px * V->_12 + py * V->_22 + pz * V->_32 + V->_42;
            o->pos[2] = px * V->_13 + py * V->_23 + pz * V->_33 + V->_43;
            o->pos[3] = l->dltType == D3DLIGHT_PARALLELPOINT ? 3.0f : (float)l->dltType;
            float dx = l->dvDirection.x, dy = l->dvDirection.y, dz = l->dvDirection.z;
            if (l->dltType == D3DLIGHT_PARALLELPOINT) { dx = -px; dy = -py; dz = -pz; }
            float vx = dx * V->_11 + dy * V->_21 + dz * V->_31, vy = dx * V->_12 + dy * V->_22 + dz * V->_32,
                  vz = dx * V->_13 + dy * V->_23 + dz * V->_33;
            float len = sqrtf(vx * vx + vy * vy + vz * vz);
            if (len > 1e-12f) { vx /= len; vy /= len; vz /= len; }
            o->dir[0] = vx; o->dir[1] = vy; o->dir[2] = vz; o->dir[3] = l->dvRange > 0 ? l->dvRange : 1e30f;
            o->att[0] = l->dvAttenuation0; o->att[1] = l->dvAttenuation1; o->att[2] = l->dvAttenuation2;
            o->att[3] = l->dvFalloff;
            if (o->att[0] == 0 && o->att[1] == 0 && o->att[2] == 0) o->att[0] = 1;
            o->spot[0] = cosf(l->dvTheta * 0.5f); o->spot[1] = cosf(l->dvPhi * 0.5f);
        }
        if (cfg.specular) c.f0[3] = 1;
    }
    c.f0[2] = n;
    ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)G.vcb, 0, NULL, &c, 0, 0);
    d->vs_dirty = 0;
    d->last_rhw = rhw;
}

static int tex_ok(Dev *d, int st)
{
    Surf *t = d->tex[st];
    return t && t->root->srv;
}

/* 3.3 */
enum { FX_TREE = 1, FX_TERRAIN = 2, FX_SOFT = 4 };
static int is_identity(const D3DMATRIX *m);
void post_note_fire(const float wpos[3], float radius, const float rgb[3], float strength);
float post_rain(void);
int shadow_sun_view(float out[3]);
static ID3D11PixelShader *g_ps_soft;
static int g_ps_soft_for = -1;
static int g_draw_upright;              /* this draw's first triangle stands up (it is no ground decal) */

static void update_ps(Dev *d, int cov, int a2c, int fx)
{
    PSC c;
    memset(&c, 0, sizeof c);
    for (int st = 0; st < 2; st++) {
        DWORD *t = d->tss[st];
        int *cc = st ? c.c1 : c.c0, *aa = st ? c.a1 : c.a0;
        cc[0] = (int)t[D3DTSS_COLOROP]; cc[1] = (int)t[D3DTSS_COLORARG1]; cc[2] = (int)t[D3DTSS_COLORARG2];
        aa[0] = (int)t[D3DTSS_ALPHAOP]; aa[1] = (int)t[D3DTSS_ALPHAARG1]; aa[2] = (int)t[D3DTSS_ALPHAARG2];
    }
    color4(d->rs[D3DRENDERSTATE_TEXTUREFACTOR], c.tf);
    if (d->rs[D3DRENDERSTATE_FOGENABLE]) {
        color4(d->rs[D3DRENDERSTATE_FOGCOLOR], c.fogc);
        DWORD tm = d->rs[D3DRENDERSTATE_FOGTABLEMODE];
        c.fogc[3] = tm ? 2.0f : 1.0f;
        c.fogt[0] = fbits(d->rs[D3DRENDERSTATE_FOGSTART]);
        c.fogt[1] = fbits(d->rs[D3DRENDERSTATE_FOGEND]);
        c.fogt[2] = fbits(d->rs[D3DRENDERSTATE_FOGDENSITY]);
        c.fogt[3] = (float)tm;
        if (tm && (d->tr[2]._34 == 0.0f)) {        /* orthographic: table fog uses z (0..1) */
            c.fogt[0] = c.fogt[0]; c.fogt[1] = c.fogt[1];
        }
    }
    c.at[0] = (float)(d->rs[D3DRENDERSTATE_ALPHAREF] & 0xff);
    c.at[1] = (float)d->rs[D3DRENDERSTATE_ALPHAFUNC];
    c.at[2] = d->rs[D3DRENDERSTATE_ALPHATESTENABLE] ? 1.0f : 0.0f;
    c.at[3] = d->rs[D3DRENDERSTATE_COLORKEYENABLE] && d->tex[0] && d->tex[0]->root->has_ckey ? 1.0f : 0.0f;
    c.pf[0] = d->rs[D3DRENDERSTATE_SPECULARENABLE] != 0 || cfg.specular;
    c.pf[1] = tex_ok(d, 0);
    c.pf[2] = tex_ok(d, 1);
    c.pf[3] = cov;
    c.xm[0] = d->alpha_mul > 0 ? d->alpha_mul : 1.0f;
    c.xm[1] = a2c ? 1.0f : 0.0f;
    if (cfg.pixel_light && !g_world_off && d->rs[D3DRENDERSTATE_LIGHTING] && d->tr[2]._34 != 0.0f) {     /* stage 6 */
        c.pl[0] = 1;
        c.pl[1] = cfg.highlights;
        c.pl[2] = 0.18f * (cfg.highlights > 0 ? 1.0f : 0.5f);
        const D3DMATRIX *V = &d->tr[1];            /* world up (z) in view space */
        float ux = V->_31, uy = V->_32, uz = V->_33, ul = sqrtf(ux * ux + uy * uy + uz * uz);
        if (ul > 1e-6f) { c.pu[0] = ux / ul; c.pu[1] = uy / ul; c.pu[2] = uz / ul; }
    }
    if (fx) {
        const D3DMATRIX *V = &d->tr[1];
        float ux = V->_31, uy = V->_32, uz = V->_33, ul = sqrtf(ux * ux + uy * uy + uz * uz);
        if (ul > 1e-6f) { c.pu[0] = ux / ul; c.pu[1] = uy / ul; c.pu[2] = uz / ul; }
    }
    if (fx & FX_TREE) {
        c.wn[0] = (float)fmod(ee_now() / 1000.0, 2000.0);
        c.wn[1] = 0.010f * cfg.wind * (1.0f + 2.0f * post_rain());
        c.wn[2] = d->tr[0]._41 * 0.37f + d->tr[0]._42 * 0.53f;
        c.wn[3] = 1;
    }
    if (fx & FX_TERRAIN) {
        if (!shadow_sun_view(c.sv)) { c.sv[0] = -0.41f; c.sv[1] = 0.52f; c.sv[2] = -0.75f; }
        c.sv[3] = cfg.terrain_detail;
    }
    if (fx & FX_SOFT) {
        c.sf[0] = 1; c.sf[1] = 0.45f;
        c.sf[2] = d->rs[D3DRENDERSTATE_SRCBLEND] == D3DBLEND_ONE ? 1.0f : 0.0f;
    }
    ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)G.pcb, 0, NULL, &c, 0, 0);
    d->ps_dirty = 0;
}

/* 3.3: the render targets of a 3D draw. A soft sprite reads the linear depth target, so that one is
   left out while such sprites are drawn. */
static void set_targets(Dev *d, int soft)
{
    ID3D11DeviceContext *x = G.ctx;
    int zb = d->rt && d->rt->zbuf;
    ID3D11ShaderResourceView *none = NULL;
    if (!soft) ID3D11DeviceContext_PSSetShaderResources(x, 3, 1, &none);
    int ms = g_msaa && msaa_active();
    ID3D11RenderTargetView *rts[4] = { ms ? G.ms_rtv : G.rtv, soft ? NULL : G.lz_rtv, G.ln_rtv, G.lw_rtv };
    int n = (!g_msaa || ms) && G.lz_rtv ? (G.lw_rtv ? 4 : 3) : 1;
    ID3D11DeviceContext_OMSetRenderTargets(x, (UINT)n, rts, zb ? (ms ? G.ms_dsv : G.dsv) : NULL);
    if (soft) ID3D11DeviceContext_PSSetShaderResources(x, 3, 1, &G.lz_srv);
}

static int soft_shader(void)
{
    if (g_ps_soft_for == g_msaa) return g_ps_soft != NULL;
    g_ps_soft_for = g_msaa;
    SAFE_RELEASE(g_ps_soft);
    size_t n = strlen(g_hlsl) + 96;
    char *src = malloc(n);
    if (!src) return 0;
    snprintf(src, n, "#define SOFT 1\n#define MSAA_N %d\n%s", g_msaa > 1 ? g_msaa : 1, g_hlsl);
    ID3DBlob *ps = ee_compile(src, "ps_main", "ps_4_0");
    free(src);
    if (ps) {
        ID3D11Device_CreatePixelShader(G.dev, ID3D10Blob_GetBufferPointer(ps), ID3D10Blob_GetBufferSize(ps), NULL, &g_ps_soft);
        ID3D10Blob_Release(ps);
    }
    if (!g_ps_soft) ee_log("soft smoke and fire: shader unavailable: off");
    return g_ps_soft != NULL;
}

static void bind_all(Dev *d)
{
    ID3D11DeviceContext *x = G.ctx;
    ID3D11DeviceContext_IASetInputLayout(x, G.il);
    ID3D11DeviceContext_VSSetShader(x, G.vs, NULL, 0);
    ID3D11DeviceContext_PSSetShader(x, G.ps, NULL, 0);
    d->cur_soft = 0;
    ID3D11Buffer *cbs[2] = { G.vcb, G.pcb };
    ID3D11DeviceContext_VSSetConstantBuffers(x, 0, 2, cbs);
    ID3D11DeviceContext_PSSetConstantBuffers(x, 0, 2, cbs);
    set_targets(d, 0);                        /* stage 5: 3D sections draw multisampled, the rest normally */
    UINT stride = sizeof(CVert), off = 0;
    ID3D11DeviceContext_IASetVertexBuffers(x, 0, 1, &G.ring_vb, &stride, &off);
    ID3D11DeviceContext_IASetIndexBuffer(x, G.ring_ib, DXGI_FORMAT_R16_UINT, 0);
    d->cur_blend = d->cur_depth = d->cur_rast = d->cur_samp[0] = d->cur_samp[1] = NULL;
    d->cur_stencil_ref = 0xffffffffu;
    memset(&d->cur_vp, 0, sizeof d->cur_vp);
    d->vs_dirty = d->ps_dirty = 1;
    g_rebind = 0;
}

static void prepare(Dev *d, DWORD fvf)
{
    if (g_rebind) bind_all(d);
    int rhw = (fvf & D3DFVF_POSITION_MASK) == D3DFVF_XYZRHW;
    D3D11_VIEWPORT v = { (float)d->vp.dwX, (float)d->vp.dwY, (float)d->vp.dwWidth, (float)d->vp.dwHeight,
                         rhw ? 0.0f : d->vp.dvMinZ, rhw ? 1.0f : d->vp.dvMaxZ };
    if (memcmp(&v, &d->cur_vp, sizeof v)) { ID3D11DeviceContext_RSSetViewports(G.ctx, 1, &v); d->cur_vp = v; }
    int lz = G.lz_rtv && !rhw && d->tr[2]._34 != 0.0f && d->rt && d->rt->zbuf && d->rs[D3DRENDERSTATE_ZENABLE] &&
             d->rs[D3DRENDERSTATE_ZWRITEENABLE] && !g_nodepth && (!g_msaa || msaa_active());
    /* coverage of a 3D overlay: 1 = its alpha, 2 = its brightness (additive glow), 3 = opaque */
    int cov = 0;
    if (G.ln_rtv && !rhw && !lz && d->tr[2]._34 != 0.0f && d->alpha_mul <= 0 && (!g_msaa || msaa_active())) {   /* a blob shadow is no overlay */
        DWORD sb = d->rs[D3DRENDERSTATE_SRCBLEND], db = d->rs[D3DRENDERSTATE_DESTBLEND];
        if (!d->rs[D3DRENDERSTATE_ALPHABLENDENABLE]) cov = 3;
        else if (db == D3DBLEND_ONE) cov = 2;
        else if (sb == D3DBLEND_SRCALPHA || db == D3DBLEND_INVSRCALPHA || sb == D3DBLEND_BOTHSRCALPHA) cov = 1;
    }
    /* stage 5: cut-out leaves (high alpha-test reference) get alpha to coverage while multisampling */
    int a2c = 0;
    if (cfg.a2c && msaa_active() && !rhw && d->rs[D3DRENDERSTATE_ALPHATESTENABLE] && (d->rs[D3DRENDERSTATE_ALPHAREF] & 255) >= 160) {
        DWORD f = d->rs[D3DRENDERSTATE_ALPHAFUNC];
        a2c = f == D3DCMP_GREATER || f == D3DCMP_GREATEREQUAL;
    }
    /* stage 6: the game's water layer (unlit, see-through, no depth writes, a blue texture) */
    int water = G.lw_rtv && !g_world_off && !rhw && d->tr[2]._34 != 0.0f && !lz && !d->rs[D3DRENDERSTATE_LIGHTING] &&
                d->rs[D3DRENDERSTATE_ALPHABLENDENABLE] && (!g_msaa || msaa_active()) && d->tex[0] &&
                (surf_upload(d->tex[0]), post_is_water(d->tex[0]));
    /* 3.3: what this draw is, for the new effects (all of them part of the world look) */
    int fx = 0;
    int persp3 = !rhw && d->tr[2]._34 != 0.0f && (!g_msaa || msaa_active());
    if (persp3 && post_enabled() && !g_world_off) {
        int lit = d->rs[D3DRENDERSTATE_LIGHTING] != 0;
        if (cfg.wind > 0 && lz && lit && d->rs[D3DRENDERSTATE_ALPHATESTENABLE] && (d->rs[D3DRENDERSTATE_ALPHAREF] & 255) >= 200 &&
            d->rs[D3DRENDERSTATE_CULLMODE] == D3DCULL_NONE) fx |= FX_TREE;
        if (cfg.terrain_detail > 0 && !lit && !water && d->tex[0] && d->tex[0]->w >= 256 && is_identity(&d->tr[0])) fx |= FX_TERRAIN;
        if (cfg.soft_particles && G.lz_srv && !lz && !water && (cov == 1 || cov == 2) && d->rs[D3DRENDERSTATE_ZENABLE] && d->tex[0] &&
            d->tex[0]->w <= 256 && g_draw_upright && soft_shader()) fx |= FX_SOFT;
    }
    int soft = (fx & FX_SOFT) != 0;
    if (soft != d->cur_soft) {
        set_targets(d, soft);
        ID3D11DeviceContext_PSSetShader(G.ctx, soft ? g_ps_soft : G.ps, NULL, 0);
        d->cur_soft = soft;
    }
    void *b = get_blend(d, lz, cov, a2c, water), *z = get_depth(d), *r = get_rast(d);
    if (b != d->cur_blend) { float f[4] = { 0 }; ID3D11DeviceContext_OMSetBlendState(G.ctx, b, f, 0xffffffffu); d->cur_blend = b; }
    UINT ref = d->rs[D3DRENDERSTATE_STENCILREF] & 0xff;
    if (z != d->cur_depth || ref != d->cur_stencil_ref) {
        ID3D11DeviceContext_OMSetDepthStencilState(G.ctx, z, ref); d->cur_depth = z; d->cur_stencil_ref = ref;
    }
    if (r != d->cur_rast) { ID3D11DeviceContext_RSSetState(G.ctx, r); d->cur_rast = r; }
    ID3D11ShaderResourceView *srv[2] = { NULL, NULL };
    for (int st = 0; st < 2; st++) {
        if (d->tex[st]) { surf_upload(d->tex[st]); srv[st] = d->tex[st]->root->srv; }
        void *s = get_sampler(d, st);
        if (s != d->cur_samp[st]) { ID3D11DeviceContext_PSSetSamplers(G.ctx, (UINT)st, 1, (ID3D11SamplerState **)&s); d->cur_samp[st] = s; }
    }
    ID3D11DeviceContext_PSSetShaderResources(G.ctx, 0, 2, srv);
    if (d->vs_dirty || d->last_rhw != rhw) update_vs(d, fvf);
    else {
        /* the vertex layout decides which material sources are valid */
        static DWORD last_fvf;
        if (fvf != last_fvf) update_vs(d, fvf);
        last_fvf = fvf;
    }
    update_ps(d, cov, a2c, fx);
}

/* ---- vertex conversion */
typedef struct { int stride, pos, posn, nrm, dif, spc, ntex, tex[8], tsz[8]; } Layout;

static void fvf_layout(DWORD fvf, Layout *L)
{
    memset(L, 0, sizeof *L);
    int o = 0;
    switch (fvf & D3DFVF_POSITION_MASK) {
    case D3DFVF_XYZ: L->posn = 3; o = 12; break;
    case D3DFVF_XYZRHW: L->posn = 4; o = 16; break;
    case D3DFVF_XYZB1: L->posn = 3; o = 16; break;
    case D3DFVF_XYZB2: L->posn = 3; o = 20; break;
    case D3DFVF_XYZB3: L->posn = 3; o = 24; break;
    case D3DFVF_XYZB4: L->posn = 3; o = 28; break;
    case D3DFVF_XYZB5: L->posn = 3; o = 32; break;
    default: L->posn = 0;
    }
    L->nrm = -1; L->dif = -1; L->spc = -1;
    if (fvf & D3DFVF_NORMAL) { L->nrm = o; o += 12; }
    if (fvf & D3DFVF_RESERVED1) o += 4;
    if (fvf & D3DFVF_DIFFUSE) { L->dif = o; o += 4; }
    if (fvf & D3DFVF_SPECULAR) { L->spc = o; o += 4; }
    L->ntex = (int)((fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT);
    for (int t = 0; t < L->ntex && t < 8; t++) {
        int f = (int)((fvf >> (16 + 2 * t)) & 3);
        int n = f == 0 ? 2 : f == 1 ? 3 : f == 2 ? 4 : 1;
        L->tex[t] = o; L->tsz[t] = n;
        o += n * 4;
    }
    L->stride = o;
}

static void convert_verts(const Layout *L, const BYTE *src, int stride, int n, CVert *dst)
{
    for (int i = 0; i < n; i++, src += stride, dst++) {
        const float *p = (const float *)src;
        dst->pos[0] = p[0]; dst->pos[1] = p[1]; dst->pos[2] = p[2];
        dst->pos[3] = L->posn == 4 ? p[3] : 1.0f;
        if (L->nrm >= 0) memcpy(dst->nrm, src + L->nrm, 12);
        else dst->nrm[0] = dst->nrm[1] = dst->nrm[2] = 0;
        dst->diff = L->dif >= 0 ? *(const DWORD *)(src + L->dif) : 0xffffffffu;
        dst->spec = L->spc >= 0 ? *(const DWORD *)(src + L->spc) : 0xff000000u;
        for (int t = 0; t < 4; t++) {
            if (t < L->ntex) {
                const float *tc = (const float *)(src + L->tex[t]);
                dst->tex[t][0] = tc[0];
                dst->tex[t][1] = L->tsz[t] > 1 ? tc[1] : 0.0f;
            } else dst->tex[t][0] = dst->tex[t][1] = 0;
        }
    }
}

static D3D11_PRIMITIVE_TOPOLOGY topo(D3DPRIMITIVETYPE t)
{
    switch (t) {
    case D3DPT_POINTLIST: return D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;
    case D3DPT_LINELIST: return D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
    case D3DPT_LINESTRIP: return D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;
    case D3DPT_TRIANGLESTRIP: return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
    default: return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    }
}

unsigned g_ring_gen;          /* +1 whenever a ring restarts: older vertex data is gone */
static int ring_map(ID3D11Buffer *buf, UINT *pos, UINT cap, UINT bytes, UINT align, void **out)
{
    D3D11_MAPPED_SUBRESOURCE m;
    UINT p = (*pos + align - 1) / align * align;
    D3D11_MAP how = D3D11_MAP_WRITE_NO_OVERWRITE;
    if (p + bytes > cap) { p = 0; how = D3D11_MAP_WRITE_DISCARD; g_ring_gen++; }
    if (FAILED(ID3D11DeviceContext_Map(G.ctx, (ID3D11Resource *)buf, 0, how, 0, &m))) return -1;
    *out = (BYTE *)m.pData + p;
    *pos = p + bytes;
    return (int)p;
}

/* ---- TraceCalls=2 frame dump */
static DWORD g_log_frame;
int dump_frame_active(void) { return cfg.debug >= 2 && g_log_frame && G.frames == g_log_frame; }
DWORD dump_frame_no(void) { return cfg.debug >= 2 ? g_log_frame : 0; }
void dump_bmp(const char *name, const DWORD *px, int w, int h, int pitch_px)
{
    char path[MAX_PATH];
    snprintf(path, sizeof path, "%s\\%s", g_dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    BITMAPFILEHEADER fh; BITMAPINFOHEADER ih;
    memset(&fh, 0, sizeof fh); memset(&ih, 0, sizeof ih);
    fh.bfType = 0x4d42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + (DWORD)w * h * 4;
    ih.biSize = sizeof ih; ih.biWidth = w; ih.biHeight = -h; ih.biPlanes = 1; ih.biBitCount = 32;
    fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f);
    for (int y = 0; y < h; y++) fwrite(px + (size_t)y * pitch_px, 4, (size_t)w, f);
    fclose(f);
}
static void dump_surf(const char *name, Surf *t)
{
    if (!t || !t->mem || t->w > 1024) return;
    DWORD *px = malloc((size_t)t->w * t->h * 4);
    if (!px) return;
    for (int y = 0; y < t->h; y++) convert_row_to_bgra(t->fmt, t->mem + (size_t)y * t->pitch, px + (size_t)y * t->w, t->w, t->has_ckey ? t : NULL);
    dump_bmp(name, px, t->w, t->h, t->w);
    free(px);
}
/* kind 0 = BGRA8, 1 = R32F (scaled), 2 = RGBA8 snorm normal */
void dump_texture(ID3D11Texture2D *src, const char *name, int kind)
{
    if (!src) return;
    D3D11_TEXTURE2D_DESC td;
    ID3D11Texture2D_GetDesc(src, &td);
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ; td.MiscFlags = 0;
    ID3D11Texture2D *st = NULL;
    if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &st))) return;
    ID3D11DeviceContext_CopyResource(G.ctx, (ID3D11Resource *)st, (ID3D11Resource *)src);
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(ID3D11DeviceContext_Map(G.ctx, (ID3D11Resource *)st, 0, D3D11_MAP_READ, 0, &m))) {
        int w = (int)td.Width, h = (int)td.Height;
        DWORD *px = malloc((size_t)w * h * 4);
        float lo = 1e30f, hi = -1e30f;
        if (kind == 1)
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                float v = fabsf(((float *)((BYTE *)m.pData + (size_t)y * m.RowPitch))[x]);
                if (v > 0 && v < 1e20f) { if (v < lo) lo = v; if (v > hi) hi = v; }
            }
        for (int y = 0; px && y < h; y++) {
            BYTE *row = (BYTE *)m.pData + (size_t)y * m.RowPitch;
            for (int x = 0; x < w; x++) {
                DWORD c;
                if (kind == 1) {
                    float v = ((float *)row)[x];
                    int g = v == 0 ? 0 : (int)(40 + 215 * (fabsf(v) - lo) / (hi > lo ? hi - lo : 1));
                    c = 0xff000000u | (v < 0 ? (DWORD)g << 16 | (DWORD)(g / 2) << 8 : (DWORD)g << 8 | (DWORD)(g / 2) << 16 | (DWORD)g);
                } else if (kind == 2) {
                    signed char *n = (signed char *)row + x * 4;
                    c = 0xff000000u | (DWORD)(n[0] + 128) << 16 | (DWORD)(n[1] + 128) << 8 | (DWORD)(n[2] + 128);
                } else c = ((DWORD *)row)[x];
                px[(size_t)y * w + x] = c;
            }
        }
        if (px) dump_bmp(name, px, w, h, w);
        if (kind == 1) ee_log("%s: range %.3f .. %.3f", name, lo, hi);
        free(px);
        ID3D11DeviceContext_Unmap(G.ctx, (ID3D11Resource *)st, 0);
    }
    ID3D11Texture2D_Release(st);
}

void dump_rt(const char *name)
{
    D3D11_TEXTURE2D_DESC td;
    ID3D11Texture2D_GetDesc(G.rt, &td);
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ; td.MiscFlags = 0;
    ID3D11Texture2D *st = NULL;
    if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &st))) return;
    ID3D11DeviceContext_CopyResource(G.ctx, (ID3D11Resource *)st, (ID3D11Resource *)G.rt);
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(ID3D11DeviceContext_Map(G.ctx, (ID3D11Resource *)st, 0, D3D11_MAP_READ, 0, &m))) {
        dump_bmp(name, m.pData, (int)td.Width, (int)td.Height, (int)(m.RowPitch / 4));
        ID3D11DeviceContext_Unmap(G.ctx, (ID3D11Resource *)st, 0);
    }
    ID3D11Texture2D_Release(st);
}

/* after Present: both rings restart, so a frame's vertices stay valid until its shadow pass */
/* v2.7.1: the engine's own message boxes and tooltips (quit / resign / restart questions, button
   hints) are drawn as flat parchment rectangles with grey bevelled buttons and black text. They
   get the in-game HUD's look instead: navy glass, cyan button outlines and light text. The
   parchment rectangles of the frame are remembered, so the text drawn on them later in the
   same frame can be lightened (text.c). */
#define MAX_PARCH 16
static RECT g_parch[MAX_PARCH];
static int g_nparch;

static int screen_box(Dev *d, const CVert *v, int nv, RECT *out)
{
    D3DMATRIX wv, wvp;
    mat_mul(&d->tr[0], &d->tr[1], &wv);
    mat_mul(&wv, &d->tr[2], &wvp);
    const float *m = &wvp._11;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < nv; i++) {
        const float *q = v[i].pos;
        float X = q[0] * m[0] + q[1] * m[4] + q[2] * m[8] + m[12], Y = q[0] * m[1] + q[1] * m[5] + q[2] * m[9] + m[13];
        float W = q[0] * m[3] + q[1] * m[7] + q[2] * m[11] + m[15];
        if (fabsf(W) < 1e-12f) W = 1;
        float sx = d->vp.dwX + (X / W + 1) * 0.5f * d->vp.dwWidth, sy = d->vp.dwY + (1 - Y / W) * 0.5f * d->vp.dwHeight;
        x0 = sx < x0 ? sx : x0; x1 = sx > x1 ? sx : x1; y0 = sy < y0 ? sy : y0; y1 = sy > y1 ? sy : y1;
    }
    SetRect(out, (int)floorf(x0 + 0.5f), (int)floorf(y0 + 0.5f), (int)floorf(x1 + 0.5f), (int)floorf(y1 + 0.5f));
    return nv > 0;
}

static int in_parch(const RECT *r)
{
    for (int i = 0; i < g_nparch; i++) {
        const RECT *p = &g_parch[i];
        if (r->left >= p->left - 2 && r->right <= p->right + 2 && r->top >= p->top - 2 && r->bottom <= p->bottom + 2) return 1;
    }
    return 0;
}

int ui_on_parchment(const RECT *r) { return cfg.dialog_skin && in_parch(r); }

/* v2.7.2: the engine's own controls outside the dialogs (lists, text fields, sliders, combo
   boxes, settings panels): black fills become navy, the grey bevels a cyan line with a dark
   inner line, and the pure-blue selection bar of a list a muted HUD blue */
#define MAX_FILLS 48
static RECT g_fill[MAX_FILLS];
static int g_nfill;
static struct { RECT r; DWORD col; int horiz, outer, valid; } g_lastline;

static int is_parchment(DWORD rgb)
{
    if (rgb == 0xe8d9ba || rgb == 0xe9e2d3) return 1;
    int R = (int)(rgb >> 16 & 0xff), G_ = (int)(rgb >> 8 & 0xff), B = (int)(rgb & 0xff);
    return R >= 0xd8 && R <= 0xf5 && G_ >= 0xc8 && G_ <= 0xec && B >= 0xa8 && B <= 0xdc && R >= G_ && G_ >= B;
}

static void set_col(CVert *v, int nv, DWORD c) { for (int i = 0; i < nv; i++) v[i].diff = c; }

static void control_skin(Dev *d, CVert *v, int nv, DWORD c, const RECT *r)
{
    DWORD rgb = c & 0xffffff, a = c >> 24;
    int w = r->right - r->left, h = r->bottom - r->top;
    if (rgb == 0 && a >= 0x40) {                                     /* panel / list / field fill */
        if (w >= (int)d->vp.dwWidth * 9 / 10 && h >= (int)d->vp.dwHeight * 9 / 10) return;   /* fades */
        if (a == 0x80 && g_nfill < MAX_FILLS) g_fill[g_nfill++] = *r;
        if (a >= 0xb0 && a < 0xe6) a = 0xe6;                          /* pop-up panels: navy shows through */
        set_col(v, nv, a << 24 | (a == 0x80 ? 0x0b1830u : 0x0a1424u));   /* more than black did */
        return;
    }
    if (c == 0xffffffffu && nv == 4 && w >= 120 && h >= 12 && h <= 64 && w >= 6 * h) {   /* white row highlight */
        set_col(v, nv, 0xff1f477eu);                                 /* (Civilization Builder lists) */
        return;
    }
    if (a == 0xff && (rgb == 0x596564 || rgb == 0xb0c2c1)) {         /* bevel: outer line cyan, inner dark */
        int horiz = h <= 1, vert = w <= 1, outer = 1;
        if ((horiz || vert) && g_lastline.valid && g_lastline.col == rgb && g_lastline.horiz == horiz && g_lastline.outer) {
            int off = horiz ? abs(r->top - g_lastline.r.top) : abs(r->left - g_lastline.r.left);
            if (off == 1) outer = 0;
        }
        g_lastline.r = *r; g_lastline.col = rgb; g_lastline.horiz = horiz; g_lastline.outer = outer; g_lastline.valid = 1;
        set_col(v, nv, outer ? 0xff4aa8b4u : 0xff0d1a30u);
        return;
    }
    if (c == 0xff0000ffu) {                                           /* list selection bar (still blue, so a */
        int sel = nv == 4 && w >= 120 && h <= 64 && w >= 4 * h;       /* player-colour bar caught by it reads */
        for (int i = 0; i < g_nfill && !sel; i++) {                  /* the same) */
            const RECT *f = &g_fill[i];
            sel = r->left >= f->left - 2 && r->right <= f->right + 2 && r->top >= f->top - 2 && r->bottom <= f->bottom + 2 &&
                  w * 10 >= (f->right - f->left) * 6;
        }
        if (sel) set_col(v, nv, 0xff1f477eu);
        return;
    }
    if (rgb == 0xffffff && a <= 0x40 && (w <= 40 || h <= 40))          /* scroll track */
        set_col(v, nv, a << 24 | 0x5dc8d2u);
}

static RECT g_outline;                 /* v2.7.2: a cyan line around a restyled tooltip / message box */
static int g_want_outline;
static void draw_outline(Dev *d, const RECT *r);

static void dialog_skin(Dev *d, CVert *v, int nv)
{
    DWORD c = v[0].diff;
    for (int i = 1; i < nv; i++) if (v[i].diff != c) return;
    DWORD rgb = c & 0xffffff, a = c >> 24;
    RECT r;
    if (is_parchment(rgb) && a >= 0xc0) {                            /* message box / tooltip parchment */
        if (!screen_box(d, v, nv, &r)) return;
        if (g_nparch < MAX_PARCH) g_parch[g_nparch++] = r;
        if (r.right - r.left >= 8 && r.bottom - r.top >= 8) { g_outline = r; g_want_outline = 1; }
        for (int i = 0; i < nv; i++) {                               /* navy glass, lighter at the top */
            RECT pr; screen_box(d, &v[i], 1, &pr);
            v[i].diff = pr.top <= r.top + 1 ? 0xff162640u : 0xff0a1424u;
        }
        return;
    }
    if (!screen_box(d, v, nv, &r)) return;
    if (!g_nparch || !in_parch(&r)) { control_skin(d, v, nv, c, &r); return; }
    if (rgb == 0xffffff && a < 0xff) {                               /* button face (brighter when pointed at) */
        float k = a <= 0x40 ? 0.0f : (a >= 0xc0 ? 1.0f : (a - 0x40) / 128.0f);
        DWORD R = (DWORD)(0x16 + (0x2c - 0x16) * k), G_ = (DWORD)(0x2a + (0x4e - 0x2a) * k), B = (DWORD)(0x46 + (0x74 - 0x46) * k);
        for (int i = 0; i < nv; i++) v[i].diff = 0xf0000000u | R << 16 | G_ << 8 | B;
    } else if (rgb == 0xb0c2c1) {                                    /* button bevel: light edge */
        for (int i = 0; i < nv; i++) v[i].diff = 0xff5dc8d2u;
    } else if (rgb == 0x596564) {                                    /* button bevel: dark edge */
        for (int i = 0; i < nv; i++) v[i].diff = 0xff3f97a2u;
    }
}

/* v2.7.3: the game keeps its 3D view off the HUD by clearing the depth to 0 under two fixed
   rectangles (the unit panel and the minimap, sized for the original HUD) and does not redraw
   the unit panel's background and stats in every frame: at high frame rates the 3D view drew
   over the part of the wider EE2K unit panel outside that rectangle (a box of map or black over
   the stats). Every HUD panel that covers most of such a rectangle and reaches the bottom of the
   view is remembered, and from the next frame on its area is protected as well. */
#define MAX_ZPROT 4
static struct { RECT r, ext, cand; int have, ncand; } g_zprot[MAX_ZPROT];
static RECT g_zframe[MAX_ZPROT];
static int g_nzframe;

static int zprot_slot(const RECT *r)
{
    for (int i = 0; i < MAX_ZPROT; i++) if (g_zprot[i].have && EqualRect(&g_zprot[i].r, r)) return i;
    for (int i = 0; i < MAX_ZPROT; i++)
        if (!g_zprot[i].have) { memset(&g_zprot[i], 0, sizeof g_zprot[i]); g_zprot[i].r = *r; g_zprot[i].have = 1; return i; }
    return -1;
}

/* called for each z=0 depth clear of the game; returns the extra area to protect (or empty) */
static int zprot_clear(const RECT *r, RECT *ext)
{
    if (!cfg.hud_protect) return 0;
    if (g_nzframe < MAX_ZPROT) g_zframe[g_nzframe++] = *r;
    int k = zprot_slot(r);
    if (k < 0 || IsRectEmpty(&g_zprot[k].ext)) return 0;
    *ext = g_zprot[k].ext;
    return 1;
}

/* v2.7.3a: only the HUD's own panel background counts: drawn after the 3D view (full-screen
   viewport, no depth test), opaque, anchored to the same screen edge as the game's rectangle,
   covering at least three quarters of it, at most 1.6 times as wide, and seen in three frames in
   a row. (2.7.3 accepted any large picture over the rectangle and could freeze a piece of the map
   next to the minimap.) */
static void zprot_loose_check(Dev *d, const CVert *v, int nv)     /* debug: what 2.7.3 would have taken */
{
    static int nlog;
    RECT b;
    if (nlog >= 40 || !screen_box(d, v, nv, &b)) return;
    for (int i = 0; i < g_nzframe; i++) {
        const RECT *p = &g_zframe[i];
        int pw = p->right - p->left, ph = p->bottom - p->top;
        if (pw < 32 || ph < 32 || b.bottom < p->bottom - 8 || b.top < p->top - ph / 2 || b.top > p->bottom - 32) continue;
        if (b.right - b.left > pw * 22 / 10 + 8) continue;
        RECT o;
        if (!IntersectRect(&o, &b, p) || (LONGLONG)(o.right - o.left) * (o.bottom - o.top) * 4 < (LONGLONG)pw * ph) continue;
        int k = zprot_slot(p);
        RECT c = b;
        if (c.bottom > p->bottom) c.bottom = p->bottom;
        if (c.left < 0) c.left = 0;
        if (c.right > G.rt_w) c.right = G.rt_w;
        if (k >= 0 && !IsRectEmpty(&g_zprot[k].ext)) { RECT u; UnionRect(&u, &g_zprot[k].ext, &c); if (EqualRect(&u, &g_zprot[k].ext)) continue; }
        nlog++;
        ee_log("HUD protection (2.7.3 rule) would take %ld,%ld-%ld,%ld for %ld,%ld-%ld,%ld: col %08lx tex %dx%d vp %lu,%lu %lux%lu ze %lu",
               b.left, b.top, b.right, b.bottom, p->left, p->top, p->right, p->bottom, v[0].diff, d->tex[0] ? d->tex[0]->w : 0,
               d->tex[0] ? d->tex[0]->h : 0, d->vp.dwX, d->vp.dwY, d->vp.dwWidth, d->vp.dwHeight, d->rs[D3DRENDERSTATE_ZENABLE]);
    }
}

static int g_mi_want;                   /* 3.2: the unit panel's background is this draw: match info after it */
static RECT g_mi_rect;
void mi_draw_in_panel(const RECT *b);
static void zprot_note(Dev *d, const CVert *v, int nv)
{
    if (cfg.debug) zprot_loose_check(d, v, nv);
    if (d->vp.dwX || d->vp.dwY || (int)d->vp.dwWidth != G.rt_w || (int)d->vp.dwHeight != G.rt_h) return;
    if (d->rs[D3DRENDERSTATE_ZENABLE]) return;
    for (int i = 0; i < nv; i++) if (v[i].diff != 0xffffffffu) return;
    RECT b;
    if (!screen_box(d, v, nv, &b)) return;
    for (int i = 0; i < g_nzframe; i++) {
        const RECT *p = &g_zframe[i];
        int pw = p->right - p->left, ph = p->bottom - p->top;
        if (pw < 32 || ph < 32) continue;
        if (p->left <= 0) { if (b.left > 1) continue; }
        else if (p->right >= G.rt_w) { if (b.right < G.rt_w - 2) continue; }
        else continue;
        if (b.bottom < p->bottom || b.top < p->top - ph / 2 || b.top > p->top + ph / 4) continue;
        if (b.right - b.left > pw * 16 / 10 + 8) continue;
        RECT o;
        if (!IntersectRect(&o, &b, p)) continue;
        if ((LONGLONG)(o.right - o.left) * (o.bottom - o.top) * 4 < (LONGLONG)pw * ph * 3) continue;
        if (p->left <= 0 && b.top > G.rt_h / 2) { g_mi_want = 1; g_mi_rect = b; }
        int k = zprot_slot(p);
        if (k < 0) continue;
        RECT e = b;
        if (e.bottom > p->bottom) e.bottom = p->bottom;     /* the view ends there */
        if (e.left < 0) e.left = 0;
        if (e.right > G.rt_w) e.right = G.rt_w;
        if (!EqualRect(&e, &g_zprot[k].cand)) { g_zprot[k].cand = e; g_zprot[k].ncand = 1; continue; }
        if (++g_zprot[k].ncand < 3) continue;
        RECT u;
        if (IsRectEmpty(&g_zprot[k].ext)) u = e; else UnionRect(&u, &g_zprot[k].ext, &e);
        if (!EqualRect(&u, &g_zprot[k].ext)) {
            g_zprot[k].ext = u;
            ee_log("HUD protection: %ld,%ld-%ld,%ld grows to %ld,%ld-%ld,%ld (panel %ld,%ld-%ld,%ld, texture %dx%d)", p->left, p->top,
                   p->right, p->bottom, u.left, u.top, u.right, u.bottom, b.left, b.top, b.right, b.bottom,
                   d->tex[0] ? d->tex[0]->w : 0, d->tex[0] ? d->tex[0]->h : 0);
        }
    }
}

void device_frame_end(void)
{
    g_nzframe = 0;
    g_nparch = 0;
    g_nfill = 0;
    g_lastline.valid = 0;
    G.ring_vb_pos = RING_VB_BYTES;
    G.ring_ib_pos = RING_IB_BYTES;
    shadow_frame_end();
    g_ring_gen++;
}

static int is_identity(const D3DMATRIX *m)
{
    D3DMATRIX I;
    identity(&I);
    return !memcmp(m, &I, sizeof I);
}

/* draw from vertex data in any FVF; idx may be NULL */
static void draw_(Dev *d, D3DPRIMITIVETYPE pt, DWORD fvf, const BYTE *v, int stride, int nv, const WORD *idx, int ni);
/* four 1-pixel bars on the inside edge of r, drawn as pre-transformed vertices */
static void draw_outline(Dev *d, const RECT *r)
{
    struct { float x, y, z, w; DWORD c; } q[24];
    float L = (float)r->left, T = (float)r->top, R = (float)r->right, B = (float)r->bottom;
    float bars[4][4] = { { L, T, R, T + 1 }, { L, B - 1, R, B }, { L, T + 1, L + 1, B - 1 }, { R - 1, T + 1, R, B - 1 } };
    for (int i = 0; i < 4; i++) {
        float x0 = bars[i][0], y0 = bars[i][1], x1 = bars[i][2], y1 = bars[i][3];
        float pts[6][2] = { { x0, y0 }, { x1, y0 }, { x0, y1 }, { x1, y0 }, { x1, y1 }, { x0, y1 } };
        for (int k = 0; k < 6; k++) { q[i * 6 + k].x = pts[k][0]; q[i * 6 + k].y = pts[k][1]; q[i * 6 + k].z = 0; q[i * 6 + k].w = 1; q[i * 6 + k].c = 0xff4aa8b4u; }
    }
    draw_(d, D3DPT_TRIANGLELIST, D3DFVF_XYZRHW | D3DFVF_DIFFUSE, (const BYTE *)q, (int)sizeof q[0], 24, NULL, 0);
}

/* 3.9: selection rings. While the 3D view is drawn its view and projection are kept (from the ground's
   draws); at the game's first 2D draw after it (the health bars, then the HUD) a ring is drawn on the
   ground under each selected unit of this player, so the HUD still covers them. */
static D3DMATRIX g_sel_vp_m;
static DWORD g_sel_f = (DWORD)-1, g_sel_done = (DWORD)-1;
static float g_sel_vx, g_sel_vy, g_sel_vw, g_sel_vh;
int mi_selected_units(float (*out)[5], int max);
int mi_camera(float M[12]);
static void sel_rings(Dev *d)
{
    static float u[256][5];
    int n = mi_selected_units(u, 256);
    if (n <= 0) return;
    enum { SEG = 28 };
    static struct { float x, y, z, w; DWORD c; } q[256 * SEG * 6 * 2 / 4];
    const float *m = &g_sel_vp_m._11;
    float C[12];                                            /* the game's camera: world to the 3D view's space */
    if (!mi_camera(C)) return;
    float k = G.rt_h > 0 ? G.rt_h / 1440.0f : 1.0f;
    int nq = 0, maxq = (int)(sizeof q / sizeof q[0]);
    for (int i = 0; i < n && nq + SEG * 12 <= maxq; i++) {
        float sp[SEG + 1][2], c[2] = { 0, 0 };
        int ok = 1;
        for (int s2 = 0; s2 <= SEG && ok; s2++) {             /* the circle on the ground, on the screen */
            float a = 6.2831853f * s2 / SEG;
            float wx = u[i][0] + u[i][3] * cosf(a) - C[9], wy = u[i][1] + u[i][3] * sinf(a) - C[10], wz = u[i][2] - C[11];
            float X = wx * C[0] + wy * C[1] + wz * C[2], Y = wx * C[3] + wy * C[4] + wz * C[5], Z = wx * C[6] + wy * C[7] + wz * C[8];
            float cx = X * m[0] + Y * m[4] + Z * m[8] + m[12], cy = X * m[1] + Y * m[5] + Z * m[9] + m[13];
            float cw = X * m[3] + Y * m[7] + Z * m[11] + m[15];
            if (cw < 1e-4f) { ok = 0; break; }
            sp[s2][0] = g_sel_vx + (cx / cw + 1) * 0.5f * g_sel_vw;
            sp[s2][1] = g_sel_vy + (1 - cy / cw) * 0.5f * g_sel_vh;
            if (s2 < SEG) { c[0] += sp[s2][0] / SEG; c[1] += sp[s2][1] / SEG; }
        }
        if (!ok) continue;
        for (int pass = 0; pass < 2; pass++) {                /* a dark edge, then the light ring on it */
            float half = (pass ? 1.25f : 2.4f) * k, off = pass ? 0 : 0.6f * k;
            DWORD col = pass ? (u[i][4] > 0 ? 0xfaffd060u : 0xfa86f5b0u) : 0xa0000000u;
            float in[SEG + 1][2], out[SEG + 1][2];
            for (int s2 = 0; s2 <= SEG; s2++) {
                float dx = sp[s2][0] - c[0], dy = sp[s2][1] - c[1], l = sqrtf(dx * dx + dy * dy);
                if (l < 1e-3f) l = 1e-3f;
                dx /= l; dy /= l;
                in[s2][0] = sp[s2][0] - dx * half; in[s2][1] = sp[s2][1] - dy * half + off;
                out[s2][0] = sp[s2][0] + dx * half; out[s2][1] = sp[s2][1] + dy * half + off;
            }
            for (int s2 = 0; s2 < SEG; s2++) {
                float *P[6] = { in[s2], out[s2], in[s2 + 1], in[s2 + 1], out[s2], out[s2 + 1] };
                for (int t = 0; t < 6; t++) { q[nq].x = P[t][0]; q[nq].y = P[t][1]; q[nq].z = 0; q[nq].w = 1; q[nq].c = col; nq++; }
            }
        }
    }
    if (!nq) return;
    DWORD rs[256], tss[2][32];
    Surf *t0 = d->tex[0], *t1 = d->tex[1];
    memcpy(rs, d->rs, sizeof rs);
    memcpy(tss, d->tss, sizeof tss);
    d->rs[D3DRENDERSTATE_ZENABLE] = 0; d->rs[D3DRENDERSTATE_ZWRITEENABLE] = 0;
    d->rs[D3DRENDERSTATE_ALPHABLENDENABLE] = 1; d->rs[D3DRENDERSTATE_SRCBLEND] = D3DBLEND_SRCALPHA; d->rs[D3DRENDERSTATE_DESTBLEND] = D3DBLEND_INVSRCALPHA;
    d->rs[D3DRENDERSTATE_ALPHATESTENABLE] = 0; d->rs[D3DRENDERSTATE_FOGENABLE] = 0; d->rs[D3DRENDERSTATE_CULLMODE] = D3DCULL_NONE;
    d->rs[D3DRENDERSTATE_LIGHTING] = 0; d->rs[D3DRENDERSTATE_STENCILENABLE] = 0;
    d->tex[0] = d->tex[1] = NULL;
    d->tss[0][D3DTSS_COLOROP] = D3DTOP_SELECTARG1; d->tss[0][D3DTSS_COLORARG1] = D3DTA_DIFFUSE;
    d->tss[0][D3DTSS_ALPHAOP] = D3DTOP_SELECTARG1; d->tss[0][D3DTSS_ALPHAARG1] = D3DTA_DIFFUSE;
    d->tss[1][D3DTSS_COLOROP] = D3DTOP_DISABLE; d->tss[1][D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    d->vs_dirty = d->ps_dirty = 1;
    draw_(d, D3DPT_TRIANGLELIST, D3DFVF_XYZRHW | D3DFVF_DIFFUSE, (const BYTE *)q, (int)sizeof q[0], nq, NULL, 0);
    memcpy(d->rs, rs, sizeof rs);
    memcpy(d->tss, tss, sizeof tss);
    d->tex[0] = t0; d->tex[1] = t1;
    d->vs_dirty = d->ps_dirty = 1;
}

static void draw(Dev *d, D3DPRIMITIVETYPE pt, DWORD fvf, const BYTE *v, int stride, int nv, const WORD *idx, int ni)
{
    /* the Direct3D 11 context is not thread-safe and the game's cursor thread blits while the
       main thread draws: every use of the context runs under the backend lock */
    LOCK();
    TM_BEGIN;
    draw_(d, pt, fvf, v, stride, nv, idx, ni);
    TM_END(0);
    UNLOCK();
}
static void draw_(Dev *d, D3DPRIMITIVETYPE pt, DWORD fvf, const BYTE *v, int stride, int nv, const WORD *idx, int ni)
{
    if (nv <= 0 || !v) return;
    int is_rhw = (fvf & D3DFVF_POSITION_MASK) == D3DFVF_XYZRHW;
    if (trace_blits_now()) {
        static DWORD lastf; static int n, northo;
        if (lastf != G.frames) { lastf = G.frames; n = 0; northo = 0; }
        if (is_rhw) {
            const float *p0 = (const float *)v;
            float x0 = p0[0], y0 = p0[1], x1 = p0[0], y1 = p0[1];
            for (int i = 1; i < nv; i++) {
                const float *q = (const float *)(v + (size_t)i * stride);
                x0 = q[0] < x0 ? q[0] : x0; x1 = q[0] > x1 ? q[0] : x1; y0 = q[1] < y0 ? q[1] : y0; y1 = q[1] > y1 ? q[1] : y1;
            }
            ee_log("[%lu] f%lu draw2d nv %d box %.0f,%.0f-%.0f,%.0f z %.3f ze %lu zw %lu zf %lu ab %lu tex %p vp %lu,%lu %lux%lu ms %d",
                   GetCurrentThreadId(), G.frames, nv, x0, y0, x1, y1, p0[2], d->rs[D3DRENDERSTATE_ZENABLE],
                   d->rs[D3DRENDERSTATE_ZWRITEENABLE], d->rs[D3DRENDERSTATE_ZFUNC], d->rs[D3DRENDERSTATE_ALPHABLENDENABLE],
                   (void *)d->tex[0], d->vp.dwX, d->vp.dwY, d->vp.dwWidth, d->vp.dwHeight, msaa_active());
        } else if (d->tr[2]._34 == 0.0f) {         /* 2D in the game's ortho projection: where on screen */
            D3DMATRIX wv, wvp;
            mat_mul(&d->tr[0], &d->tr[1], &wv);
            mat_mul(&wv, &d->tr[2], &wvp);
            const float *m = &wvp._11;
            float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
            for (int i = 0; i < nv; i++) {
                const float *q = (const float *)(v + (size_t)i * stride);
                float X = q[0] * m[0] + q[1] * m[4] + q[2] * m[8] + m[12], Y = q[0] * m[1] + q[1] * m[5] + q[2] * m[9] + m[13];
                float Z = q[0] * m[2] + q[1] * m[6] + q[2] * m[10] + m[14], W = q[0] * m[3] + q[1] * m[7] + q[2] * m[11] + m[15];
                if (fabsf(W) < 1e-12f) W = 1;
                float sx = d->vp.dwX + (X / W + 1) * 0.5f * d->vp.dwWidth, sy = d->vp.dwY + (1 - Y / W) * 0.5f * d->vp.dwHeight;
                float sz = Z / W;
                x0 = sx < x0 ? sx : x0; x1 = sx > x1 ? sx : x1; y0 = sy < y0 ? sy : y0; y1 = sy > y1 ? sy : y1;
                z0 = sz < z0 ? sz : z0; z1 = sz > z1 ? sz : z1;
            }
            int off = 12 + ((fvf & D3DFVF_NORMAL) ? 12 : 0);
            DWORD col = (fvf & D3DFVF_DIFFUSE) ? *(const DWORD *)(v + off) : 0xffffffffu;
            float u0 = 1e9f, v0 = 1e9f, u1 = -1e9f, v1 = -1e9f;
            Layout TL; fvf_layout(fvf, &TL);
            if (TL.ntex > 0)
                for (int i = 0; i < nv; i++) {
                    const float *tc = (const float *)(v + (size_t)i * stride + TL.tex[0]);
                    u0 = tc[0] < u0 ? tc[0] : u0; u1 = tc[0] > u1 ? tc[0] : u1; v0 = tc[1] < v0 ? tc[1] : v0; v1 = tc[1] > v1 ? tc[1] : v1;
                }

            Surf *tt = d->tex[0];
            northo++;
            ee_log("[%lu] f%lu ortho nv %d ni %d box %.0f,%.0f-%.0f,%.0f z %.3f..%.3f col %08lx tex %p %dx%d ze %lu zw %lu zf %lu "
                   "ab %lu %lu/%lu at %lu op %lu vp %lu,%lu %lux%lu ms %d",
                   GetCurrentThreadId(), G.frames, nv, ni, x0, y0, x1, y1, z0, z1, col, (void *)tt, tt ? tt->w : 0, tt ? tt->h : 0,
                   d->rs[D3DRENDERSTATE_ZENABLE], d->rs[D3DRENDERSTATE_ZWRITEENABLE], d->rs[D3DRENDERSTATE_ZFUNC],
                   d->rs[D3DRENDERSTATE_ALPHABLENDENABLE], d->rs[D3DRENDERSTATE_SRCBLEND], d->rs[D3DRENDERSTATE_DESTBLEND],
                   d->rs[D3DRENDERSTATE_ALPHATESTENABLE], d->tss[0][D3DTSS_COLOROP], d->vp.dwX, d->vp.dwY, d->vp.dwWidth,
                   d->vp.dwHeight, msaa_active());
            if (trace_blits_now() && TL.ntex > 0 && d->tex[0])
                ee_log("[%lu] f%lu   uv %.4f,%.4f-%.4f,%.4f texels %.1f,%.1f-%.1f,%.1f", GetCurrentThreadId(), G.frames, u0, v0, u1, v1,
                       u0 * d->tex[0]->w, v0 * d->tex[0]->h, u1 * d->tex[0]->w, v1 * d->tex[0]->h);
        } else if (n++ < 3 || northo) {           /* the first 3D draws, and any 3D drawn after the HUD began */
            D3DMATRIX wv, wvp;
            mat_mul(&d->tr[0], &d->tr[1], &wv);
            mat_mul(&wv, &d->tr[2], &wvp);
            const float *m = &wvp._11;
            float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
            for (int i = 0; i < nv; i++) {
                const float *q = (const float *)(v + (size_t)i * stride);
                float X = q[0] * m[0] + q[1] * m[4] + q[2] * m[8] + m[12], Y = q[0] * m[1] + q[1] * m[5] + q[2] * m[9] + m[13];
                float W = q[0] * m[3] + q[1] * m[7] + q[2] * m[11] + m[15];
                if (W < 1e-6f) continue;
                float sx = d->vp.dwX + (X / W + 1) * 0.5f * d->vp.dwWidth, sy = d->vp.dwY + (1 - Y / W) * 0.5f * d->vp.dwHeight;
                x0 = sx < x0 ? sx : x0; x1 = sx > x1 ? sx : x1; y0 = sy < y0 ? sy : y0; y1 = sy > y1 ? sy : y1;
            }
            ee_log("[%lu] f%lu draw fvf %03lx nv %d persp 1 tex %p ze %lu zw %lu zf %lu ab %lu box %.0f,%.0f-%.0f,%.0f after %d ortho",
                   GetCurrentThreadId(), G.frames, fvf, nv, (void *)d->tex[0], d->rs[D3DRENDERSTATE_ZENABLE],
                   d->rs[D3DRENDERSTATE_ZWRITEENABLE], d->rs[D3DRENDERSTATE_ZFUNC], d->rs[D3DRENDERSTATE_ALPHABLENDENABLE],
                   x0, y0, x1, y1, northo);
        }
    }
    int persp = !is_rhw && d->tr[2]._34 != 0.0f;
    if (persp && is_identity(&d->tr[0]) && !d->rs[D3DRENDERSTATE_LIGHTING] && d->rs[D3DRENDERSTATE_ZWRITEENABLE] && d->vp.dwWidth) {
        mat_mul(&d->tr[1], &d->tr[2], &g_sel_vp_m);          /* 3.9: the ground's view, for the selection rings */
        g_sel_vx = (float)d->vp.dwX; g_sel_vy = (float)d->vp.dwY; g_sel_vw = (float)d->vp.dwWidth; g_sel_vh = (float)d->vp.dwHeight;
        g_sel_f = G.frames;

    }
    /* stage 3: the game has switched to its 2D projection - the 3D view is complete (the
       multisampled section goes on: 2D health bars and the water still test against its depth) */
    if (!persp && shadow_pending()) shadow_flush_3d();
    if (!persp && g_sel_f == G.frames && g_sel_done != G.frames) { g_sel_done = G.frames; sel_rings(d); }
    if (persp && g_msaa && !msaa_active()) msaa_begin();
    /* the game's round blob shadows: with real shadows they stay only as faint contact shading */
    d->alpha_mul = 0;
    if (persp && cfg.shadows && cfg.blob_alpha < 1.0f && G.lz_rtv && g_shadow_bypass != 1 && g_shadow_bypass != 3 &&
        !d->rs[D3DRENDERSTATE_ZWRITEENABLE] && d->tex[0]) {
        surf_upload(d->tex[0]);
        if (d->tex[0]->root->blob) {
            if (cfg.blob_alpha <= 0.0f) return;
            d->alpha_mul = cfg.blob_alpha;
        }
    }
    Layout L;
    fvf_layout(fvf, &L);
    if (!L.posn) { UNIMPL("draw without position"); return; }
    if (!stride) stride = L.stride;
    /* 3.3: sprites without depth writes (smoke, fire, flashes): does it stand up, and is it a fire? */
    g_draw_upright = 0;
    if (persp && post_enabled() && !g_world_off && !d->rs[D3DRENDERSTATE_ZWRITEENABLE] && d->rs[D3DRENDERSTATE_ALPHABLENDENABLE] &&
        (!d->rs[D3DRENDERSTATE_LIGHTING] || nv <= 4) &&   /* effect puffs are lit single quads; see-through models (a building being placed, a fading body) are lit meshes */
        d->tex[0] && d->tex[0]->w <= 256 && nv >= 3 && d->alpha_mul <= 0 && (cfg.soft_particles || cfg.fire_light > 0)) {
        const float *W = &d->tr[0]._11;
        float wp[3][3], c[3] = { 0, 0, 0 };
        int i0 = idx && ni >= 3 ? idx[0] : 0, i1 = idx && ni >= 3 ? idx[1] : 1, i2 = idx && ni >= 3 ? idx[2] : 2;
        int id[3] = { i0 < nv ? i0 : 0, i1 < nv ? i1 : 0, i2 < nv ? i2 : 0 };
        for (int k = 0; k < 3; k++) {
            const float *q = (const float *)(v + (size_t)id[k] * stride);
            for (int a = 0; a < 3; a++) wp[k][a] = q[0] * W[a] + q[1] * W[4 + a] + q[2] * W[8 + a] + W[12 + a];
        }
        float e1[3] = { wp[1][0] - wp[0][0], wp[1][1] - wp[0][1], wp[1][2] - wp[0][2] };
        float e2[3] = { wp[2][0] - wp[0][0], wp[2][1] - wp[0][1], wp[2][2] - wp[0][2] };
        float n[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
        float nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        g_draw_upright = nl > 1e-12f && fabsf(n[2]) / nl < 0.8f;          /* the world's up is z */
        int additive = d->rs[D3DRENDERSTATE_DESTBLEND] == D3DBLEND_ONE;
        if (cfg.fire_light > 0 && d->tex[0]->w <= 128 && (additive || g_draw_upright)) {
            surf_upload(d->tex[0]);
            const Surf *r = d->tex[0]->root;
            const float *a = r->avg;
            if (r->avg_ok && a[0] > 0.08f && a[0] >= a[1] && a[0] > a[2] * 1.5f + 0.03f) {      /* a warm texture: flames */
                float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
                int step = nv > 64 ? nv / 64 : 1;
                for (int k = 0; k < nv; k += step) {
                    const float *q = (const float *)(v + (size_t)k * stride);
                    for (int ax = 0; ax < 3; ax++) {
                        float w = q[0] * W[ax] + q[1] * W[4 + ax] + q[2] * W[8 + ax] + W[12 + ax];
                        if (w < lo[ax]) lo[ax] = w;
                        if (w > hi[ax]) hi[ax] = w;
                    }
                }
                for (int ax = 0; ax < 3; ax++) c[ax] = (lo[ax] + hi[ax]) * 0.5f;
                float rad = 0.5f * sqrtf((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[1] - lo[1]) * (hi[1] - lo[1]) + (hi[2] - lo[2]) * (hi[2] - lo[2]));
                DWORD col = L.dif >= 0 ? *(const DWORD *)(v + L.dif) : 0xffffffffu;
                if (d->rs[D3DRENDERSTATE_LIGHTING]) {
                    float ma = d->mat.diffuse.a > d->mat.emissive.a ? d->mat.diffuse.a : d->mat.emissive.a;
                    if (ma <= 0) ma = 1;
                    col = (DWORD)(fminf(ma, 1.0f) * 255.0f) << 24 | 0xffffff;
                }
                float al = additive ? ((col >> 16 & 255) + (col >> 8 & 255) + (col & 255)) / 765.0f : (col >> 24) / 255.0f;
                if (rad < 12.0f) post_note_fire(c, rad, a, al);
            }
        }
    }
    if ((UINT)nv * sizeof(CVert) > RING_VB_BYTES) { UNIMPL("draw larger than the vertex ring"); return; }
    void *vp;
    int vo = ring_map(G.ring_vb, &G.ring_vb_pos, RING_VB_BYTES, (UINT)nv * sizeof(CVert), sizeof(CVert), &vp);
    if (vo < 0) return;
    convert_verts(&L, v, stride, nv, (CVert *)vp);
    if (!persp && !is_rhw && cfg.dialog_skin && !d->tex[0]) dialog_skin(d, (CVert *)vp, nv);
    if (!persp && !is_rhw && g_nzframe && d->tex[0]) zprot_note(d, (CVert *)vp, nv);
    if (cfg.hud_skip_test && !persp && !is_rhw && d->tex[0] && G.frames % 6 >= 2) {
        RECT b;
        if (screen_box(d, (CVert *)vp, nv, &b) && b.left <= 0 && b.right >= 500 && b.top > 900 && b.bottom >= G.rt_h - 100 && b.top < G.rt_h - 120) {
            ID3D11DeviceContext_Unmap(G.ctx, (ID3D11Resource *)G.ring_vb, 0);
            return;
        }
    }
    ID3D11DeviceContext_Unmap(G.ctx, (ID3D11Resource *)G.ring_vb, 0);
    int base = vo / (int)sizeof(CVert);
    int fan = pt == D3DPT_TRIANGLEFAN;
    int count = idx ? ni : nv;
    int nidx = fan ? (count >= 3 ? (count - 2) * 3 : 0) : (idx ? ni : 0);
    int io = -1;
    if (nidx) {
        void *ip;
        io = ring_map(G.ring_ib, &G.ring_ib_pos, RING_IB_BYTES, (UINT)nidx * 2, 4, &ip);
        if (io < 0) return;
        WORD *o = ip;
        if (fan) {
            for (int k = 1; k + 1 < count; k++) {
                *o++ = idx ? idx[0] : 0;
                *o++ = idx ? idx[k] : (WORD)k;
                *o++ = idx ? idx[k + 1] : (WORD)(k + 1);
            }
        } else memcpy(o, idx, (size_t)ni * 2);
        ID3D11DeviceContext_Unmap(G.ctx, (ID3D11Resource *)G.ring_ib, 0);
    }
    prepare(d, fvf);
    if (cfg.debug >= 2) {                     /* TraceCalls=2: dump one frame of draws */
        static int nlog;
        static D3DMATRIX last_view;
        if (!g_log_frame && d->tr[2]._34 != 0.0f && G.frames > 0) g_log_frame = G.frames + 60;   /* ~10 s into the match */
        {   /* a file "ee2k_dump_now" next to the game dumps the next frame again */
            static DWORD checked;
            if (G.frames != checked && G.frames % 8 == 0) {
                checked = G.frames;
                char p[MAX_PATH];
                snprintf(p, sizeof p, "%s\\ee2k_dump_now", g_dir);
                if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) { DeleteFileA(p); g_log_frame = G.frames + 2; nlog = 0; ee_log("dump of frame %lu", g_log_frame); }
            }
        }
        if (dump_frame_active() && nlog < 900) {
            nlog++;
            int rhw = (fvf & D3DFVF_POSITION_MASK) == D3DFVF_XYZRHW;
            Surf *tt = d->tex[0];
            DWORD c0 = L.dif >= 0 ? *(const DWORD *)(v + L.dif) : 0;
            if (rhw) {
                const float *p0 = (const float *)v;
                ee_log("#%d 2d pt %d nv %d ni %d v0 %.0f %.0f z %.3f ab %lu zen %lu zw %lu at %lu tex %p %dx%d col0 %08lx", nlog,
                       pt, nv, ni, p0[0], p0[1], p0[2], d->rs[D3DRENDERSTATE_ALPHABLENDENABLE], d->rs[D3DRENDERSTATE_ZENABLE],
                       d->rs[D3DRENDERSTATE_ZWRITEENABLE], d->rs[D3DRENDERSTATE_ALPHATESTENABLE], (void *)tt, tt ? tt->w : 0, tt ? tt->h : 0, c0);
            } else {
                if (memcmp(&last_view, &d->tr[1], sizeof last_view)) {
                    last_view = d->tr[1];
                    const float *vw = &d->tr[1]._11, *pr = &d->tr[2]._11;
                    ee_log("view %.4f %.4f %.4f %.4f / %.4f %.4f %.4f %.4f / %.4f %.4f %.4f %.4f / %.3f %.3f %.3f %.3f",
                           vw[0], vw[1], vw[2], vw[3], vw[4], vw[5], vw[6], vw[7], vw[8], vw[9], vw[10], vw[11], vw[12], vw[13], vw[14], vw[15]);
                    ee_log("proj %.3f %.3f %.3f %.3f / %.3f %.3f %.3f %.3f / %.3f %.3f %.3f %.3f / %.2f %.2f %.2f %.2f",
                           pr[0], pr[1], pr[2], pr[3], pr[4], pr[5], pr[6], pr[7], pr[8], pr[9], pr[10], pr[11], pr[12], pr[13], pr[14], pr[15]);
                }
                const float *w = &d->tr[0]._11;
                const float *p0 = (const float *)v;
                float X = p0[0], Y = p0[1], Z = p0[2];
                ee_log("#%d 3d pt %d fvf %03lx nv %d ni %d W[%.2f %.2f %.2f|%.2f %.2f %.2f|%.2f %.2f %.2f|%.1f %.1f %.1f] v0 %.1f %.1f %.1f "
                       "lit %lu ab %lu %lu/%lu zw %lu at %lu/%lu cull %lu tex %p %dx%d op %lu/%lu col0 %08lx", nlog,
                       pt, fvf, nv, ni, w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10], w[12], w[13], w[14],
                       X, Y, Z, d->rs[D3DRENDERSTATE_LIGHTING], d->rs[D3DRENDERSTATE_ALPHABLENDENABLE], d->rs[D3DRENDERSTATE_SRCBLEND],
                       d->rs[D3DRENDERSTATE_DESTBLEND], d->rs[D3DRENDERSTATE_ZWRITEENABLE], d->rs[D3DRENDERSTATE_ALPHATESTENABLE],
                       d->rs[D3DRENDERSTATE_ALPHAREF], d->rs[D3DRENDERSTATE_CULLMODE], (void *)tt, tt ? tt->w : 0, tt ? tt->h : 0,
                       d->tss[0][D3DTSS_COLOROP], d->tss[1][D3DTSS_COLOROP], c0);
                if (nv == 4 && !d->rs[D3DRENDERSTATE_ZWRITEENABLE]) {
                    const float *a = (const float *)v, *b = (const float *)(v + stride), *c = (const float *)(v + 2 * stride),
                                *e = (const float *)(v + 3 * stride);
                    ee_log("   quad %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f upright %d mat a %.2f",
                           a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2], e[0], e[1], e[2], g_draw_upright, d->mat.diffuse.a);
                }
                if (d->rs[D3DRENDERSTATE_LIGHTING]) {
                    int nl = 0;
                    for (int i = 0; i < MAX_LIGHTS; i++) if (d->light_on[i]) {
                        const D3DLIGHT7 *l = &d->light[i];
                        if (!nl) ee_log("   light %d type %d dif %.2f %.2f %.2f amb %.2f %.2f %.2f dir %.3f %.3f %.3f pos %.1f %.1f %.1f",
                                        i, l->dltType, l->dcvDiffuse.r, l->dcvDiffuse.g, l->dcvDiffuse.b, l->dcvAmbient.r, l->dcvAmbient.g,
                                        l->dcvAmbient.b, l->dvDirection.x, l->dvDirection.y, l->dvDirection.z, l->dvPosition.x, l->dvPosition.y, l->dvPosition.z);
                        nl++;
                    }
                    ee_log("   %d lights, ambient %08lx, colorvertex %lu src %lu/%lu/%lu, mat dif %.2f %.2f %.2f %.2f amb %.2f %.2f %.2f emi %.2f %.2f %.2f",
                           nl, d->rs[D3DRENDERSTATE_AMBIENT], d->rs[D3DRENDERSTATE_COLORVERTEX], d->rs[D3DRENDERSTATE_DIFFUSEMATERIALSOURCE],
                           d->rs[D3DRENDERSTATE_AMBIENTMATERIALSOURCE], d->rs[D3DRENDERSTATE_EMISSIVEMATERIALSOURCE],
                           d->mat.diffuse.r, d->mat.diffuse.g, d->mat.diffuse.b, d->mat.diffuse.a, d->mat.ambient.r, d->mat.ambient.g,
                           d->mat.ambient.b, d->mat.emissive.r, d->mat.emissive.g, d->mat.emissive.b);
                }
                static Surf *dumped[64]; static int nd;
                if (tt && nd < 64) {
                    int seen = 0;
                    for (int k = 0; k < nd; k++) if (dumped[k] == tt) seen = 1;
                    if (!seen && (!d->rs[D3DRENDERSTATE_ZWRITEENABLE] || tt->w <= 128)) {
                        char nm[64]; snprintf(nm, sizeof nm, "dump_tex_%p.bmp", (void *)tt);
                        dump_surf(nm, tt); dumped[nd++] = tt;
                    }
                }
            }
        }
    }
    ID3D11DeviceContext_IASetPrimitiveTopology(G.ctx, topo(pt));
    if (nidx) ID3D11DeviceContext_DrawIndexed(G.ctx, (UINT)nidx, (UINT)(io / 2), base);
    else if (!fan) ID3D11DeviceContext_Draw(G.ctx, (UINT)nv, (UINT)base);
    if (g_want_outline) { g_want_outline = 0; draw_outline(d, &g_outline); }
    if (g_mi_want) { g_mi_want = 0; mi_draw_in_panel(&g_mi_rect); }
    if (d->alpha_mul > 0) { d->alpha_mul = 0; d->ps_dirty = 1; }
    if (persp && G.lz_rtv) {                  /* stage 3: record receivers, casters and the sun */
        int lit = d->rs[D3DRENDERSTATE_LIGHTING] != 0;
        if (d->rt && d->rt->zbuf && d->rs[D3DRENDERSTATE_ZENABLE] && d->rs[D3DRENDERSTATE_ZWRITEENABLE]) {
            D3DMATRIX wv;
            mat_mul(&d->tr[0], &d->tr[1], &wv);
            if (!lit && is_identity(&d->tr[0])) { shadow_receiver(v, stride, nv, &wv, &d->tr[2], &d->vp); post_note_ground(d->tex[0], nv); }
            else if (cfg.shadows && (pt == D3DPT_TRIANGLELIST || pt == D3DPT_TRIANGLESTRIP || pt == D3DPT_TRIANGLEFAN) &&
                     (nidx || !fan)) {
                Surf *t = d->tex[0] ? d->tex[0]->root : NULL;
                ID3D11ShaderResourceView *srv = t ? t->srv : NULL;
                float aref = 0;
                if (d->rs[D3DRENDERSTATE_ALPHATESTENABLE]) {
                    DWORD f = d->rs[D3DRENDERSTATE_ALPHAFUNC], r = d->rs[D3DRENDERSTATE_ALPHAREF] & 255;
                    if (f == D3DCMP_GREATER || f == D3DCMP_GREATEREQUAL)
                        aref = ((float)r + (f == D3DCMP_GREATER ? 1.0f : 0.0f) - 0.5f) / 255.0f;
                }
                if (t && t->keyed && aref < 0.004f) aref = 0.004f;
                shadow_caster(v, stride, &wv, &d->tr[2], base, nv, io, nidx, topo(pt), srv, aref);
            }
        }
        if (lit && !cfg.sun_fixed) {
            for (int i = 0; i < 8; i++)
                if (d->light_on[i] && d->light[i].dltType == D3DLIGHT_DIRECTIONAL) {
                    float dir[3] = { d->light[i].dvDirection.x, d->light[i].dvDirection.y, d->light[i].dvDirection.z };
                    shadow_sun(dir, &d->tr[1]);
                    break;
                }
        } else if (lit) shadow_sun((const float[3]){ 0, 0, -1 }, &d->tr[1]);
    }
}

/* ---- full-screen / rectangle quads (present, blits, partial clears) */
void quad_draw(ID3D11ShaderResourceView *srv, const RECT *dst, const RECT *src, int sw, int sh, int mode,
               int dst_w, int dst_h, const float *color)
{
    QC q;
    memset(&q, 0, sizeof q);
    q.dst[0] = dst->left * 2.0f / dst_w - 1; q.dst[1] = 1 - dst->top * 2.0f / dst_h;
    q.dst[2] = dst->right * 2.0f / dst_w - 1; q.dst[3] = 1 - dst->bottom * 2.0f / dst_h;
    if (src) { q.src[0] = (float)src->left / sw; q.src[1] = (float)src->top / sh; q.src[2] = (float)src->right / sw; q.src[3] = (float)src->bottom / sh; }
    else { q.src[0] = q.src[1] = 0; q.src[2] = q.src[3] = 1; }
    if (color) memcpy(q.col, color, 16);
    q.mode[0] = srv ? 1 : 0;
    q.mode[1] = (mode & 2) && G.gamma_on;
    q.mode[2] = (mode & 4) != 0;               /* keep alpha and blend over the target */
    ID3D11DeviceContext *x = G.ctx;
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)G.qcb, 0, NULL, &q, 0, 0);
    ID3D11DeviceContext_IASetInputLayout(x, NULL);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D11DeviceContext_VSSetShader(x, G.vs_quad, NULL, 0);
    ID3D11DeviceContext_PSSetShader(x, G.ps_quad, NULL, 0);
    ID3D11Buffer *cbs[3] = { G.vcb, G.pcb, G.qcb };
    ID3D11DeviceContext_VSSetConstantBuffers(x, 0, 3, cbs);
    ID3D11DeviceContext_PSSetConstantBuffers(x, 0, 3, cbs);
    ID3D11ShaderResourceView *v[3] = { srv, NULL, G.gamma_srv };
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 3, v);
    ID3D11SamplerState *s[2] = { (mode & 1) ? G.smp_linear : G.smp_point, G.smp_point };
    ID3D11DeviceContext_PSSetSamplers(x, 0, 2, s);
    float f[4] = { 0 };
    ID3D11DeviceContext_OMSetBlendState(x, (mode & 4) && G.bs_alpha ? G.bs_alpha : G.bs_opaque, f, 0xffffffffu);
    ID3D11DeviceContext_OMSetDepthStencilState(x, G.dss_off, 0);
    ID3D11DeviceContext_RSSetState(x, G.rs_plain);
    D3D11_VIEWPORT vp = { 0, 0, (float)dst_w, (float)dst_h, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
    ID3D11DeviceContext_Draw(x, 4, 0);
    g_rebind = 1;
}

/* stage 4: the text quads of one DC session, sampled from the coverage atlas */
/* v2.7.2: a copy of the picture under the text, so dark text that lands on a dark panel can be
   drawn light (the Civilization Builder lists, the restyled dialogs) */
static int text_bg_copy(void)
{
    if (!G.rt) return 0;
    if (g_text_bg && (g_text_bg_w != G.rt_w || g_text_bg_h != G.rt_h)) { SAFE_RELEASE(g_text_bg_srv); SAFE_RELEASE(g_text_bg); }
    if (!g_text_bg) {
        D3D11_TEXTURE2D_DESC td = { (UINT)G.rt_w, (UINT)G.rt_h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &g_text_bg))) { g_text_bg = NULL; return 0; }
        if (FAILED(ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)g_text_bg, NULL, &g_text_bg_srv))) {
            SAFE_RELEASE(g_text_bg); return 0;
        }
        g_text_bg_w = G.rt_w; g_text_bg_h = G.rt_h;
    }
    ID3D11DeviceContext_CopyResource(G.ctx, (ID3D11Resource *)g_text_bg, (ID3D11Resource *)G.rt);
    return 1;
}

void text_draw_batch(ID3D11Buffer *vb, UINT n, ID3D11ShaderResourceView *srv, int dark)
{
    if (!g_vs_text || !n) return;
    QC q;
    memset(&q, 0, sizeof q);
    q.src[0] = 2.0f / G.rt_w;
    q.src[1] = -2.0f / G.rt_h;
    ID3D11DeviceContext *x = G.ctx;
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)G.qcb, 0, NULL, &q, 0, 0);
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &G.rtv, NULL);
    UINT stride = 20, off = 0;
    ID3D11DeviceContext_IASetInputLayout(x, g_il_text);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_IASetVertexBuffers(x, 0, 1, &vb, &stride, &off);
    int ct = cfg.text_mode == 2 && g_ps_text_ct && g_bs_text_ct;
    ID3D11DeviceContext_VSSetShader(x, g_vs_text, NULL, 0);
    int ac = dark && cfg.text_light && (ct ? g_ps_text_ct_ac != NULL : g_ps_text_ac != NULL) && text_bg_copy();
    ID3D11DeviceContext_PSSetShader(x, ct ? (ac ? g_ps_text_ct_ac : g_ps_text_ct) : (ac ? g_ps_text_ac : g_ps_text), NULL, 0);
    if (ac) ID3D11DeviceContext_PSSetShaderResources(x, 3, 1, &g_text_bg_srv);
    ID3D11Buffer *cbs[3] = { G.vcb, G.pcb, G.qcb };
    ID3D11DeviceContext_VSSetConstantBuffers(x, 0, 3, cbs);
    ID3D11DeviceContext_PSSetConstantBuffers(x, 0, 3, cbs);
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &srv);
    ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &G.smp_point);
    float f[4] = { 0 };
    ID3D11DeviceContext_OMSetBlendState(x, ct ? g_bs_text_ct : G.bs_alpha, f, 0xffffffffu);
    ID3D11DeviceContext_OMSetDepthStencilState(x, G.dss_off, 0);
    ID3D11DeviceContext_RSSetState(x, G.rs_plain);
    D3D11_VIEWPORT vp = { 0, 0, (float)G.rt_w, (float)G.rt_h, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
    ID3D11DeviceContext_Draw(x, n, 0);
    ID3D11ShaderResourceView *none = NULL;
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &none);
    if (ac) ID3D11DeviceContext_PSSetShaderResources(x, 3, 1, &none);
    /* the ring vertex buffer must be bound again for the next 3D draw */
    UINT s2 = sizeof(CVert);
    ID3D11DeviceContext_IASetVertexBuffers(x, 0, 1, &G.ring_vb, &s2, &off);
    g_rebind = 1;
}

/* clear depth (and stencil) inside a rectangle: the game protects its HUD from the 3D view by
   clearing the depth under the minimap to 0, so partial depth clears must stay partial */
static ID3D11DepthStencilState *dss_zclear[2];
static ID3D11BlendState *bs_nocolor;
static void depth_rect_clear(ID3D11DepthStencilView *dsv, const RECT *r, float z, int stencil_too, UINT8 sv)
{
    if (!dsv) return;
    if (!bs_nocolor) {
        D3D11_BLEND_DESC bd;
        memset(&bd, 0, sizeof bd);
        bd.RenderTarget[0].SrcBlend = bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
        bd.RenderTarget[0].DestBlend = bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
        bd.RenderTarget[0].BlendOp = bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = 0;
        ID3D11Device_CreateBlendState(G.dev, &bd, &bs_nocolor);
        for (int k = 0; k < 2; k++) {
            D3D11_DEPTH_STENCIL_DESC ds;
            memset(&ds, 0, sizeof ds);
            ds.DepthEnable = TRUE;
            ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
            ds.DepthFunc = D3D11_COMPARISON_ALWAYS;
            ds.StencilEnable = k;
            ds.StencilReadMask = ds.StencilWriteMask = 0xff;
            D3D11_DEPTH_STENCILOP_DESC op = { D3D11_STENCIL_OP_REPLACE, D3D11_STENCIL_OP_REPLACE, D3D11_STENCIL_OP_REPLACE, D3D11_COMPARISON_ALWAYS };
            ds.FrontFace = ds.BackFace = op;
            ID3D11Device_CreateDepthStencilState(G.dev, &ds, &dss_zclear[k]);
        }
    }
    QC q;
    memset(&q, 0, sizeof q);
    q.dst[0] = r->left * 2.0f / G.rt_w - 1; q.dst[1] = 1 - r->top * 2.0f / G.rt_h;
    q.dst[2] = r->right * 2.0f / G.rt_w - 1; q.dst[3] = 1 - r->bottom * 2.0f / G.rt_h;
    q.src[0] = z < 0 ? 0 : (z > 1 ? 1 : z);
    q.mode[3] = 1;
    ID3D11DeviceContext *x = G.ctx;
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)G.qcb, 0, NULL, &q, 0, 0);
    ID3D11DeviceContext_OMSetRenderTargets(x, 0, NULL, dsv);
    ID3D11DeviceContext_IASetInputLayout(x, NULL);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D11DeviceContext_VSSetShader(x, G.vs_quad, NULL, 0);
    ID3D11DeviceContext_PSSetShader(x, G.ps_quad, NULL, 0);
    ID3D11Buffer *cbs[3] = { G.vcb, G.pcb, G.qcb };
    ID3D11DeviceContext_VSSetConstantBuffers(x, 0, 3, cbs);
    ID3D11DeviceContext_PSSetConstantBuffers(x, 0, 3, cbs);
    float f[4] = { 0 };
    ID3D11DeviceContext_OMSetBlendState(x, bs_nocolor, f, 0xffffffffu);
    ID3D11DeviceContext_OMSetDepthStencilState(x, dss_zclear[stencil_too ? 1 : 0], sv);
    ID3D11DeviceContext_RSSetState(x, G.rs_plain);
    D3D11_VIEWPORT vp = { 0, 0, (float)G.rt_w, (float)G.rt_h, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
    ID3D11DeviceContext_Draw(x, 4, 0);
    g_rebind = 1;
}

/* ================================================================== IDirect3DDevice7 */
static HRESULT WINAPI v_QueryInterface(IDirect3DDevice7 *This, REFIID iid, void **out)
{
    if (IsEqualGUID(iid, &IID_IUnknown) || IsEqualGUID(iid, &IID_IDirect3DDevice7)) {
        *out = This; IDirect3DDevice7_AddRef(This); return S_OK;
    }
    *out = NULL;
    return E_NOINTERFACE;
}
static ULONG WINAPI v_AddRef(IDirect3DDevice7 *This) { return (ULONG)InterlockedIncrement(&dev_from(This)->ref); }
static ULONG WINAPI v_Release(IDirect3DDevice7 *This)
{
    Dev *d = dev_from(This);
    LONG n = InterlockedDecrement(&d->ref);
    if (n == 0) {
        LOCK();
        if (g_dev == d) g_dev = NULL;
        for (int i = 0; i < 8; i++) if (d->tex[i]) IDirectDrawSurface7_Release((IDirectDrawSurface7 *)d->tex[i]);
        if (d->rt) IDirectDrawSurface7_Release((IDirectDrawSurface7 *)d->rt);
        for (int i = 0; i < MAX_SB; i++) free(d->sb[i]);
        free(d->rec);
        UNLOCK();
        free(d);
    }
    return (ULONG)(n < 0 ? 0 : n);
}

static void fill_caps(D3DDEVICEDESC7 *c, const GUID *g)
{
    memset(c, 0, sizeof *c);
    c->dwDevCaps = D3DDEVCAPS_FLOATTLVERTEX | D3DDEVCAPS_EXECUTESYSTEMMEMORY | D3DDEVCAPS_TLVERTEXSYSTEMMEMORY |
                   D3DDEVCAPS_TEXTUREVIDEOMEMORY | D3DDEVCAPS_DRAWPRIMTLVERTEX | D3DDEVCAPS_CANRENDERAFTERFLIP |
                   D3DDEVCAPS_DRAWPRIMITIVES2 | D3DDEVCAPS_DRAWPRIMITIVES2EX | D3DDEVCAPS_HWRASTERIZATION |
                   D3DDEVCAPS_TEXTURESYSTEMMEMORY | D3DDEVCAPS_CANBLTSYSTONONLOCAL | D3DDEVCAPS_HWTRANSFORMANDLIGHT;
    D3DPRIMCAPS p;
    memset(&p, 0, sizeof p);
    p.dwSize = sizeof p;
    p.dwMiscCaps = D3DPMISCCAPS_CULLCCW | D3DPMISCCAPS_CULLCW | D3DPMISCCAPS_CULLNONE | D3DPMISCCAPS_MASKZ;
    p.dwRasterCaps = D3DPRASTERCAPS_DITHER | D3DPRASTERCAPS_ZTEST | D3DPRASTERCAPS_FOGVERTEX | D3DPRASTERCAPS_FOGTABLE |
                     D3DPRASTERCAPS_MIPMAPLODBIAS | D3DPRASTERCAPS_ZBIAS | D3DPRASTERCAPS_FOGRANGE |
                     D3DPRASTERCAPS_ANISOTROPY | D3DPRASTERCAPS_WFOG | D3DPRASTERCAPS_ZFOG | D3DPRASTERCAPS_SUBPIXEL;
    p.dwZCmpCaps = p.dwAlphaCmpCaps = 0xff;
    p.dwSrcBlendCaps = p.dwDestBlendCaps = 0x1fff;
    p.dwShadeCaps = D3DPSHADECAPS_COLORGOURAUDRGB | D3DPSHADECAPS_SPECULARGOURAUDRGB | D3DPSHADECAPS_ALPHAGOURAUDBLEND |
                    D3DPSHADECAPS_FOGGOURAUD | D3DPSHADECAPS_COLORFLATRGB;
    p.dwTextureCaps = D3DPTEXTURECAPS_PERSPECTIVE | D3DPTEXTURECAPS_ALPHA | D3DPTEXTURECAPS_TRANSPARENCY |
                      D3DPTEXTURECAPS_BORDER | D3DPTEXTURECAPS_PROJECTED;
    p.dwTextureFilterCaps = D3DPTFILTERCAPS_NEAREST | D3DPTFILTERCAPS_LINEAR | D3DPTFILTERCAPS_MIPNEAREST |
                            D3DPTFILTERCAPS_MIPLINEAR | D3DPTFILTERCAPS_LINEARMIPNEAREST | D3DPTFILTERCAPS_LINEARMIPLINEAR |
                            D3DPTFILTERCAPS_MINFPOINT | D3DPTFILTERCAPS_MINFLINEAR | D3DPTFILTERCAPS_MINFANISOTROPIC |
                            D3DPTFILTERCAPS_MIPFPOINT | D3DPTFILTERCAPS_MIPFLINEAR | D3DPTFILTERCAPS_MAGFPOINT |
                            D3DPTFILTERCAPS_MAGFLINEAR | D3DPTFILTERCAPS_MAGFANISOTROPIC;
    p.dwTextureBlendCaps = D3DPTBLENDCAPS_DECAL | D3DPTBLENDCAPS_MODULATE | D3DPTBLENDCAPS_DECALALPHA |
                           D3DPTBLENDCAPS_MODULATEALPHA | D3DPTBLENDCAPS_COPY | D3DPTBLENDCAPS_ADD;
    p.dwTextureAddressCaps = D3DPTADDRESSCAPS_WRAP | D3DPTADDRESSCAPS_MIRROR | D3DPTADDRESSCAPS_CLAMP |
                             D3DPTADDRESSCAPS_BORDER | D3DPTADDRESSCAPS_INDEPENDENTUV;
    c->dpcLineCaps = c->dpcTriCaps = p;
    c->dwDeviceRenderBitDepth = DDBD_16 | DDBD_32;
    c->dwDeviceZBufferBitDepth = DDBD_16 | DDBD_24 | DDBD_32;
    c->dwMinTextureWidth = c->dwMinTextureHeight = 1;
    c->dwMaxTextureWidth = c->dwMaxTextureHeight = 8192;
    c->dwMaxTextureRepeat = 8192;
    c->dwMaxTextureAspectRatio = 8192;
    c->dwMaxAnisotropy = 16;
    c->dvGuardBandLeft = c->dvGuardBandTop = -16384.0f;
    c->dvGuardBandRight = c->dvGuardBandBottom = 16384.0f;
    c->dwStencilCaps = 0xff;
    c->dwFVFCaps = 8 | D3DFVFCAPS_DONOTSTRIPELEMENTS;
    c->dwTextureOpCaps = D3DTEXOPCAPS_DISABLE | D3DTEXOPCAPS_SELECTARG1 | D3DTEXOPCAPS_SELECTARG2 | D3DTEXOPCAPS_MODULATE |
                         D3DTEXOPCAPS_MODULATE2X | D3DTEXOPCAPS_MODULATE4X | D3DTEXOPCAPS_ADD | D3DTEXOPCAPS_ADDSIGNED |
                         D3DTEXOPCAPS_ADDSIGNED2X | D3DTEXOPCAPS_SUBTRACT | D3DTEXOPCAPS_ADDSMOOTH |
                         D3DTEXOPCAPS_BLENDDIFFUSEALPHA | D3DTEXOPCAPS_BLENDTEXTUREALPHA | D3DTEXOPCAPS_BLENDFACTORALPHA |
                         D3DTEXOPCAPS_BLENDTEXTUREALPHAPM | D3DTEXOPCAPS_BLENDCURRENTALPHA |
                         D3DTEXOPCAPS_MODULATEALPHA_ADDCOLOR | D3DTEXOPCAPS_MODULATECOLOR_ADDALPHA |
                         D3DTEXOPCAPS_MODULATEINVALPHA_ADDCOLOR | D3DTEXOPCAPS_MODULATEINVCOLOR_ADDALPHA |
                         D3DTEXOPCAPS_DOTPRODUCT3;
    c->wMaxTextureBlendStages = 2;
    c->wMaxSimultaneousTextures = 2;
    c->dwMaxActiveLights = 8;
    c->dvMaxVertexW = 1e10f;
    c->deviceGUID = *g;
    c->wMaxUserClipPlanes = 0;
    c->wMaxVertexBlendMatrices = 0;
    c->dwVertexProcessingCaps = D3DVTXPCAPS_TEXGEN | D3DVTXPCAPS_MATERIALSOURCE7 | D3DVTXPCAPS_VERTEXFOG |
                                D3DVTXPCAPS_DIRECTIONALLIGHTS | D3DVTXPCAPS_POSITIONALLIGHTS | D3DVTXPCAPS_LOCALVIEWER;
}

static HRESULT WINAPI v_GetCaps(IDirect3DDevice7 *This, LPD3DDEVICEDESC7 c)
{
    (void)This;
    if (!c) return DDERR_INVALIDPARAMS;
    fill_caps(c, &IID_IDirect3DTnLHalDevice);
    return D3D_OK;
}

static const int tex_fmts32[] = { FMT_A8R8G8B8, FMT_X8R8G8B8 };
static const int tex_fmts_all[] = { FMT_A8R8G8B8, FMT_X8R8G8B8, FMT_R5G6B5, FMT_X1R5G5B5, FMT_A1R5G5B5, FMT_A4R4G4B4 };

static HRESULT WINAPI v_EnumTextureFormats(IDirect3DDevice7 *This, LPD3DENUMPIXELFORMATSCALLBACK cb, LPVOID ctx)
{
    (void)This;
    TRACE("Device::EnumTextureFormats");
    if (!cb) return DDERR_INVALIDPARAMS;
    const int *list = cfg.force32 ? tex_fmts32 : tex_fmts_all;
    int n = cfg.force32 ? 2 : 6;
    for (int i = 0; i < n; i++) {
        DDPIXELFORMAT pf;
        pf_from_fmt(list[i], &pf);
        if (cb(&pf, ctx) == D3DENUMRET_CANCEL) break;
    }
    return D3D_OK;
}

static HRESULT WINAPI v_BeginScene(IDirect3DDevice7 *This) { if (dump_frame_active()) ee_log("BeginScene"); if (trace_blits_now()) ee_log("[%lu] f%lu BeginScene", GetCurrentThreadId(), G.frames); dev_from(This)->in_scene = 1; return D3D_OK; }
static HRESULT WINAPI v_EndScene(IDirect3DDevice7 *This)
{
    if (dump_frame_active()) ee_log("EndScene");
    LOCK();
    shadow_flush();
    UNLOCK();
    dev_from(This)->in_scene = 0;
    return D3D_OK;
}

static HRESULT WINAPI v_GetDirect3D(IDirect3DDevice7 *This, LPDIRECT3D7 *out)
{
    Dev *d = dev_from(This);
    if (!out) return DDERR_INVALIDPARAMS;
    *out = (LPDIRECT3D7)&d->dd->d3dVtbl;
    IDirectDraw7_AddRef((IDirectDraw7 *)d->dd);
    return D3D_OK;
}

static HRESULT WINAPI v_SetRenderTarget(IDirect3DDevice7 *This, IDirectDrawSurface7 *s, DWORD f)
{
    Dev *d = dev_from(This);
    Surf *t = surf_from(s);
    (void)f;
    if (!t) return DDERR_INVALIDPARAMS;
    if (t->kind == SK_PRIMARY && t->next) t = t->next;
    if (t->kind != SK_BACK) { UNIMPL("SetRenderTarget to an off-screen surface"); return D3D_OK; }
    LOCK();
    IDirectDrawSurface7_AddRef((IDirectDrawSurface7 *)t);
    if (d->rt) IDirectDrawSurface7_Release((IDirectDrawSurface7 *)d->rt);
    d->rt = t;
    g_rebind = 1;
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_GetRenderTarget(IDirect3DDevice7 *This, IDirectDrawSurface7 **out)
{
    Dev *d = dev_from(This);
    if (!out) return DDERR_INVALIDPARAMS;
    *out = (IDirectDrawSurface7 *)d->rt;
    if (d->rt) IDirectDrawSurface7_AddRef(*out);
    return D3D_OK;
}

static HRESULT WINAPI v_Clear(IDirect3DDevice7 *This, DWORD n, LPD3DRECT rects, DWORD flags, D3DCOLOR color, D3DVALUE z, DWORD stencil)
{
    Dev *d = dev_from(This);
    TRACE("Device::Clear");
    if (dump_frame_active()) ee_log("Clear n %lu flags %lx color %08lx z %.2f rect0 %ld,%ld-%ld,%ld", n, flags, color, z,
                                    n && rects ? rects[0].x1 : 0, n && rects ? rects[0].y1 : 0, n && rects ? rects[0].x2 : 0, n && rects ? rects[0].y2 : 0);
    if (cfg.debug >= 2) {
        static char seen[40][160];
        static int ns;
        char sig[160];
        snprintf(sig, sizeof sig, "Clear n %lu flags %lx color %08lx z %.2f stencil %lu vp %lu,%lu %lux%lu rect0 %ld,%ld-%ld,%ld", n, flags, color, z, stencil,
                 d->vp.dwX, d->vp.dwY, d->vp.dwWidth, d->vp.dwHeight, n && rects ? rects[0].x1 : -1, n && rects ? rects[0].y1 : -1,
                 n && rects ? rects[0].x2 : -1, n && rects ? rects[0].y2 : -1);
        int known = 0;
        for (int i = 0; i < ns; i++) known |= !strcmp(seen[i], sig);
        if (!known && ns < 40) { strcpy(seen[ns++], sig); ee_log("%s", sig); }
    }
    if (trace_blits_now())
        ee_log("[%lu] f%lu Clear n %lu flags %lx color %08lx z %.2f vp %lu,%lu %lux%lu rect0 %ld,%ld-%ld,%ld rect1 %ld,%ld-%ld,%ld",
               GetCurrentThreadId(), G.frames, n, flags, color, z, d->vp.dwX, d->vp.dwY, d->vp.dwWidth, d->vp.dwHeight,
               n && rects ? rects[0].x1 : -1, n && rects ? rects[0].y1 : -1, n && rects ? rects[0].x2 : -1, n && rects ? rects[0].y2 : -1,
               n > 1 && rects ? rects[1].x1 : -1, n > 1 && rects ? rects[1].y1 : -1, n > 1 && rects ? rects[1].x2 : -1, n > 1 && rects ? rects[1].y2 : -1);
    LOCK();
    RECT vpr = { (LONG)d->vp.dwX, (LONG)d->vp.dwY, (LONG)(d->vp.dwX + d->vp.dwWidth), (LONG)(d->vp.dwY + d->vp.dwHeight) };
    int full = vpr.left <= 0 && vpr.top <= 0 && vpr.right >= G.rt_w && vpr.bottom >= G.rt_h;
    float col[4];
    color4(color, col);
    float c2[4] = { col[0], col[1], col[2], 1.0f };
    UINT dsf = ((flags & D3DCLEAR_ZBUFFER) ? D3D11_CLEAR_DEPTH : 0) | ((flags & D3DCLEAR_STENCIL) ? D3D11_CLEAR_STENCIL : 0);
    if ((flags & D3DCLEAR_ZBUFFER) && shadow_pending()) shadow_flush_3d();
    ID3D11RenderTargetView *crtv = active_rtv();
    if ((!n || !rects) && full) {
        if (flags & D3DCLEAR_TARGET) ID3D11DeviceContext_ClearRenderTargetView(G.ctx, crtv, c2);
        if (dsf && G.dsv) ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.dsv, dsf, z, (UINT8)stencil);
        if (dsf && G.ms_dsv) ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.ms_dsv, dsf, z, (UINT8)stencil);
        if (flags & D3DCLEAR_ZBUFFER) shadow_lz_clear(NULL);
    } else {
        int cnt = (n && rects) ? (int)n : 1;
        RECT full = { 0, 0, G.rt_w, G.rt_h };
        for (int i = 0; i < cnt; i++) {
            RECT r = vpr;
            if (n && rects) { RECT q = { rects[i].x1, rects[i].y1, rects[i].x2, rects[i].y2 }; IntersectRect(&r, &q, &vpr); }
            IntersectRect(&r, &r, &full);
            if (r.right <= r.left || r.bottom <= r.top) continue;
            if (flags & D3DCLEAR_TARGET) {
                ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &crtv, NULL);
                quad_draw(NULL, &r, NULL, 1, 1, 0, G.rt_w, G.rt_h, c2);
            }
            if (dsf) {
                if (r.left == 0 && r.top == 0 && r.right == G.rt_w && r.bottom == G.rt_h) {
                    ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.dsv, dsf, z, (UINT8)stencil);
                    if (G.ms_dsv) ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.ms_dsv, dsf, z, (UINT8)stencil);
                } else {
                    depth_rect_clear(G.dsv, &r, z, (flags & D3DCLEAR_STENCIL) != 0, (UINT8)stencil);
                    if (G.ms_dsv) depth_rect_clear(G.ms_dsv, &r, z, (flags & D3DCLEAR_STENCIL) != 0, (UINT8)stencil);
                    RECT e;
                    if ((flags & D3DCLEAR_ZBUFFER) && z <= 0.0f && zprot_clear(&r, &e) && IntersectRect(&e, &e, &vpr)) {
                        depth_rect_clear(G.dsv, &e, z, 0, 0);       /* the rest of the EE2K panel (see zprot_note) */
                        if (G.ms_dsv) depth_rect_clear(G.ms_dsv, &e, z, 0, 0);
                        shadow_lz_clear(&e);
                    }
                }
                if (flags & D3DCLEAR_ZBUFFER) shadow_lz_clear(&r);
            }
        }
        g_rebind = 1;
    }
    UNLOCK();
    return D3D_OK;
}

static int tr_index(D3DTRANSFORMSTATETYPE t)
{
    if (t == D3DTRANSFORMSTATE_WORLD) return 0;
    if (t == D3DTRANSFORMSTATE_VIEW) return 1;
    if (t == D3DTRANSFORMSTATE_PROJECTION) return 2;
    if (t >= D3DTRANSFORMSTATE_TEXTURE0 && t <= D3DTRANSFORMSTATE_TEXTURE7) return 16 + (t - D3DTRANSFORMSTATE_TEXTURE0);
    if ((int)t == 256) return 0;                           /* D3DTRANSFORMSTATE_WORLD (DX7 alias) */
    return -1;
}

static HRESULT WINAPI v_SetTransform(IDirect3DDevice7 *This, D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m)
{
    Dev *d = dev_from(This);
    int i = tr_index(t);
    if (i < 0 || !m) return DDERR_INVALIDPARAMS;
    LOCK();
    if (d->recording && d->rec) { d->rec->tr_mask[i] = 1; d->rec->tr[i] = *m; }
    else { d->tr[i] = *m; d->vs_dirty = 1; }
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_GetTransform(IDirect3DDevice7 *This, D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m)
{
    Dev *d = dev_from(This);
    int i = tr_index(t);
    if (i < 0 || !m) return DDERR_INVALIDPARAMS;
    *m = d->tr[i];
    return D3D_OK;
}

static HRESULT WINAPI v_MultiplyTransform(IDirect3DDevice7 *This, D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m)
{
    Dev *d = dev_from(This);
    int i = tr_index(t);
    if (i < 0 || !m) return DDERR_INVALIDPARAMS;
    LOCK();
    mat_mul(m, &d->tr[i], &d->tr[i]);
    d->vs_dirty = 1;
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_SetViewport(IDirect3DDevice7 *This, LPD3DVIEWPORT7 v)
{
    Dev *d = dev_from(This);
    if (!v) return DDERR_INVALIDPARAMS;
    LOCK();
    if (d->recording && d->rec) { d->rec->vp_set = 1; d->rec->vp = *v; }
    else { d->vp = *v; d->vs_dirty = 1; }
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_GetViewport(IDirect3DDevice7 *This, LPD3DVIEWPORT7 v) { if (!v) return DDERR_INVALIDPARAMS; *v = dev_from(This)->vp; return D3D_OK; }

static HRESULT WINAPI v_SetMaterial(IDirect3DDevice7 *This, LPD3DMATERIAL7 m)
{
    Dev *d = dev_from(This);
    if (!m) return DDERR_INVALIDPARAMS;
    LOCK();
    D3DMATERIAL7 c = *m;
    if (cfg.specular && c.specular.r + c.specular.g + c.specular.b < 0.01f) {
        c.specular.r = c.specular.g = c.specular.b = 0.35f;
        c.power = cfg.spec_power;
    }
    if (d->recording && d->rec) { d->rec->mat_set = 1; d->rec->mat = c; }
    else { d->mat = c; d->vs_dirty = 1; }
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_GetMaterial(IDirect3DDevice7 *This, LPD3DMATERIAL7 m) { if (!m) return DDERR_INVALIDPARAMS; *m = dev_from(This)->mat; return D3D_OK; }

static HRESULT WINAPI v_SetLight(IDirect3DDevice7 *This, DWORD i, LPD3DLIGHT7 l)
{
    Dev *d = dev_from(This);
    if (!l || i >= MAX_LIGHTS) return DDERR_INVALIDPARAMS;
    LOCK();
    d->light[i] = *l;
    d->light_set[i] = 1;
    d->vs_dirty = 1;
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_GetLight(IDirect3DDevice7 *This, DWORD i, LPD3DLIGHT7 l)
{
    Dev *d = dev_from(This);
    if (!l || i >= MAX_LIGHTS || !d->light_set[i]) return DDERR_INVALIDPARAMS;
    *l = d->light[i];
    return D3D_OK;
}

static HRESULT WINAPI v_SetRenderState(IDirect3DDevice7 *This, D3DRENDERSTATETYPE s, DWORD v)
{
    Dev *d = dev_from(This);
    if ((unsigned)s >= 256) return DDERR_INVALIDPARAMS;
    LOCK();
    if (d->recording && d->rec) { d->rec->rs_mask[s] = 1; d->rec->rs[s] = v; }
    else if (d->rs[s] != v) {
        d->rs[s] = v;
        d->vs_dirty = 1;
    }
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_GetRenderState(IDirect3DDevice7 *This, D3DRENDERSTATETYPE s, LPDWORD v)
{
    if ((unsigned)s >= 256 || !v) return DDERR_INVALIDPARAMS;
    *v = dev_from(This)->rs[s];
    return D3D_OK;
}

/* ---- state blocks */
static HRESULT WINAPI v_BeginStateBlock(IDirect3DDevice7 *This)
{
    Dev *d = dev_from(This);
    TRACE("Device::BeginStateBlock");
    LOCK();
    free(d->rec);
    d->rec = calloc(1, sizeof(SBlock));
    d->recording = 1;
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_EndStateBlock(IDirect3DDevice7 *This, LPDWORD h)
{
    Dev *d = dev_from(This);
    if (!h) return DDERR_INVALIDPARAMS;
    LOCK();
    d->recording = 0;
    int i;
    for (i = 1; i < MAX_SB && d->sb[i]; i++) {}
    if (i == MAX_SB || !d->rec) { UNLOCK(); return DDERR_OUTOFMEMORY; }
    d->rec->used = 1;
    d->sb[i] = d->rec;
    d->rec = NULL;
    *h = (DWORD)i;
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_SetTexture(IDirect3DDevice7 *This, DWORD st, IDirectDrawSurface7 *s);
static HRESULT WINAPI v_SetTextureStageState(IDirect3DDevice7 *This, DWORD st, D3DTEXTURESTAGESTATETYPE t, DWORD v);
static HRESULT WINAPI v_ApplyStateBlock(IDirect3DDevice7 *This, DWORD h)
{
    Dev *d = dev_from(This);
    if (h >= MAX_SB || !d->sb[h]) return D3DERR_INVALIDSTATEBLOCK;
    SBlock *b = d->sb[h];
    for (int i = 0; i < 256; i++) if (b->rs_mask[i]) v_SetRenderState(This, (D3DRENDERSTATETYPE)i, b->rs[i]);
    for (int s = 0; s < 8; s++) for (int i = 0; i < 32; i++) if (b->tss_mask[s][i]) v_SetTextureStageState(This, (DWORD)s, (D3DTEXTURESTAGESTATETYPE)i, b->tss[s][i]);
    for (int s = 0; s < 8; s++) if (b->tex_mask[s]) v_SetTexture(This, (DWORD)s, (IDirectDrawSurface7 *)b->tex[s]);
    LOCK();
    for (int i = 0; i < 24; i++) if (b->tr_mask[i]) d->tr[i] = b->tr[i];
    if (b->vp_set) d->vp = b->vp;
    if (b->mat_set) d->mat = b->mat;
    d->vs_dirty = 1;
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_CaptureStateBlock(IDirect3DDevice7 *This, DWORD h)
{
    Dev *d = dev_from(This);
    if (h >= MAX_SB || !d->sb[h]) return D3DERR_INVALIDSTATEBLOCK;
    SBlock *b = d->sb[h];
    LOCK();
    for (int i = 0; i < 256; i++) if (b->rs_mask[i]) b->rs[i] = d->rs[i];
    for (int s = 0; s < 8; s++) for (int i = 0; i < 32; i++) if (b->tss_mask[s][i]) b->tss[s][i] = d->tss[s][i];
    for (int s = 0; s < 8; s++) if (b->tex_mask[s]) b->tex[s] = d->tex[s];
    for (int i = 0; i < 24; i++) if (b->tr_mask[i]) b->tr[i] = d->tr[i];
    if (b->vp_set) b->vp = d->vp;
    if (b->mat_set) b->mat = d->mat;
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_DeleteStateBlock(IDirect3DDevice7 *This, DWORD h)
{
    Dev *d = dev_from(This);
    if (h >= MAX_SB || !d->sb[h]) return D3DERR_INVALIDSTATEBLOCK;
    LOCK();
    free(d->sb[h]);
    d->sb[h] = NULL;
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_CreateStateBlock(IDirect3DDevice7 *This, D3DSTATEBLOCKTYPE t, LPDWORD h)
{
    Dev *d = dev_from(This);
    (void)t;
    if (!h) return DDERR_INVALIDPARAMS;
    LOCK();
    int i;
    for (i = 1; i < MAX_SB && d->sb[i]; i++) {}
    if (i == MAX_SB) { UNLOCK(); return DDERR_OUTOFMEMORY; }
    SBlock *b = calloc(1, sizeof *b);
    b->used = 1;
    memset(b->rs_mask, 1, sizeof b->rs_mask);
    memset(b->tss_mask, 1, sizeof b->tss_mask);
    memset(b->tr_mask, 1, sizeof b->tr_mask);
    memset(b->tex_mask, 1, sizeof b->tex_mask);
    b->vp_set = b->mat_set = 1;
    d->sb[i] = b;
    *h = (DWORD)i;
    UNLOCK();
    v_CaptureStateBlock(This, (DWORD)i);
    return D3D_OK;
}

static HRESULT WINAPI v_PreLoad(IDirect3DDevice7 *This, IDirectDrawSurface7 *s)
{
    (void)This;
    LOCK();
    surf_upload(surf_from(s));
    UNLOCK();
    return D3D_OK;
}

/* ---- drawing */
static HRESULT WINAPI v_DrawPrimitive(IDirect3DDevice7 *This, D3DPRIMITIVETYPE pt, DWORD fvf, LPVOID v, DWORD n, DWORD f)
{
    (void)f;
    TRACE("Device::DrawPrimitive");
    LOCK();
    draw(dev_from(This), pt, fvf, v, 0, (int)n, NULL, 0);
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_DrawIndexedPrimitive(IDirect3DDevice7 *This, D3DPRIMITIVETYPE pt, DWORD fvf, LPVOID v, DWORD nv,
                                             LPWORD idx, DWORD ni, DWORD f)
{
    (void)f;
    TRACE("Device::DrawIndexedPrimitive");
    LOCK();
    draw(dev_from(This), pt, fvf, v, 0, (int)nv, idx, (int)ni);
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_SetClipStatus(IDirect3DDevice7 *This, LPD3DCLIPSTATUS c) { (void)This; (void)c; return D3D_OK; }
static HRESULT WINAPI v_GetClipStatus(IDirect3DDevice7 *This, LPD3DCLIPSTATUS c) { (void)This; if (c) memset(c, 0, sizeof *c); return D3D_OK; }

static void strided_to_flat(DWORD fvf, LPD3DDRAWPRIMITIVESTRIDEDDATA s, int n, BYTE **out, int *stride)
{
    Layout L;
    fvf_layout(fvf, &L);
    BYTE *buf = malloc((size_t)L.stride * n + 16);
    for (int i = 0; i < n; i++) {
        BYTE *o = buf + (size_t)i * L.stride;
        memcpy(o, (BYTE *)s->position.lpvData + (size_t)i * s->position.dwStride, (size_t)L.posn * 4);
        if (L.nrm >= 0) memcpy(o + L.nrm, (BYTE *)s->normal.lpvData + (size_t)i * s->normal.dwStride, 12);
        if (L.dif >= 0) memcpy(o + L.dif, (BYTE *)s->diffuse.lpvData + (size_t)i * s->diffuse.dwStride, 4);
        if (L.spc >= 0) memcpy(o + L.spc, (BYTE *)s->specular.lpvData + (size_t)i * s->specular.dwStride, 4);
        for (int t = 0; t < L.ntex && t < D3DDP_MAXTEXCOORD; t++)
            memcpy(o + L.tex[t], (BYTE *)s->textureCoords[t].lpvData + (size_t)i * s->textureCoords[t].dwStride, (size_t)L.tsz[t] * 4);
    }
    *out = buf;
    *stride = L.stride;
}

static HRESULT WINAPI v_DrawPrimitiveStrided(IDirect3DDevice7 *This, D3DPRIMITIVETYPE pt, DWORD fvf,
                                             LPD3DDRAWPRIMITIVESTRIDEDDATA s, DWORD n, DWORD f)
{
    (void)f;
    TRACE("Device::DrawPrimitiveStrided");
    if (!s || !n) return D3D_OK;
    BYTE *buf; int st;
    LOCK();
    strided_to_flat(fvf, s, (int)n, &buf, &st);
    draw(dev_from(This), pt, fvf, buf, st, (int)n, NULL, 0);
    UNLOCK();
    free(buf);
    return D3D_OK;
}

static HRESULT WINAPI v_DrawIndexedPrimitiveStrided(IDirect3DDevice7 *This, D3DPRIMITIVETYPE pt, DWORD fvf,
                                                    LPD3DDRAWPRIMITIVESTRIDEDDATA s, DWORD nv, LPWORD idx, DWORD ni, DWORD f)
{
    (void)f;
    TRACE("Device::DrawIndexedPrimitiveStrided");
    if (!s || !nv) return D3D_OK;
    BYTE *buf; int st;
    LOCK();
    strided_to_flat(fvf, s, (int)nv, &buf, &st);
    draw(dev_from(This), pt, fvf, buf, st, (int)nv, idx, (int)ni);
    UNLOCK();
    free(buf);
    return D3D_OK;
}

static HRESULT WINAPI v_DrawPrimitiveVB(IDirect3DDevice7 *This, D3DPRIMITIVETYPE pt, LPDIRECT3DVERTEXBUFFER7 vb, DWORD start, DWORD n, DWORD f)
{
    VBuf *b = (VBuf *)vb;
    (void)f;
    TRACE("Device::DrawPrimitiveVB");
    if (!b || start + n > b->count) return DDERR_INVALIDPARAMS;
    LOCK();
    draw(dev_from(This), pt, b->fvf, b->mem + (size_t)start * b->stride, (int)b->stride, (int)n, NULL, 0);
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_DrawIndexedPrimitiveVB(IDirect3DDevice7 *This, D3DPRIMITIVETYPE pt, LPDIRECT3DVERTEXBUFFER7 vb, DWORD start,
                                               DWORD nv, LPWORD idx, DWORD ni, DWORD f)
{
    VBuf *b = (VBuf *)vb;
    (void)f;
    TRACE("Device::DrawIndexedPrimitiveVB");
    if (!b || start + nv > b->count) return DDERR_INVALIDPARAMS;
    LOCK();
    draw(dev_from(This), pt, b->fvf, b->mem + (size_t)start * b->stride, (int)b->stride, (int)nv, idx, (int)ni);
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_ComputeSphereVisibility(IDirect3DDevice7 *This, LPD3DVECTOR c, LPD3DVALUE r, DWORD n, DWORD f, LPDWORD out)
{
    Dev *d = dev_from(This);
    (void)f;
    TRACE("Device::ComputeSphereVisibility");
    if (!c || !r || !out) return DDERR_INVALIDPARAMS;
    D3DMATRIX vp, m;
    mat_mul(&d->tr[1], &d->tr[2], &vp);
    mat_mul(&d->tr[0], &vp, &m);
    /* frustum planes from the combined matrix (row vectors): left, right, top, bottom, front, back */
    float P[6][4];
    for (int k = 0; k < 4; k++) {
        float c1 = (&m._11)[k * 4 + 0], c2 = (&m._11)[k * 4 + 1], c3 = (&m._11)[k * 4 + 2], c4 = (&m._11)[k * 4 + 3];
        P[0][k] = c4 + c1; P[1][k] = c4 - c1; P[2][k] = c4 - c2; P[3][k] = c4 + c2; P[4][k] = c3; P[5][k] = c4 - c3;
    }
    for (int p = 0; p < 6; p++) {
        float l = sqrtf(P[p][0] * P[p][0] + P[p][1] * P[p][1] + P[p][2] * P[p][2]);
        if (l > 1e-20f) for (int k = 0; k < 4; k++) P[p][k] /= l;
    }
    for (DWORD i = 0; i < n; i++) {
        DWORD res = 0;
        for (int p = 0; p < 6; p++) {
            float dist = P[p][0] * c[i].x + P[p][1] * c[i].y + P[p][2] * c[i].z + P[p][3];
            if (dist < -r[i]) res |= (1u << p) | (0x1000u << p);
            else if (dist < r[i]) res |= 1u << p;
        }
        out[i] = res;
    }
    return D3D_OK;
}

static HRESULT WINAPI v_GetTexture(IDirect3DDevice7 *This, DWORD st, IDirectDrawSurface7 **out)
{
    Dev *d = dev_from(This);
    if (st >= 8 || !out) return DDERR_INVALIDPARAMS;
    *out = (IDirectDrawSurface7 *)d->tex[st];
    if (*out) IDirectDrawSurface7_AddRef(*out);
    return D3D_OK;
}

static HRESULT WINAPI v_SetTexture(IDirect3DDevice7 *This, DWORD st, IDirectDrawSurface7 *s)
{
    Dev *d = dev_from(This);
    if (st >= 8) return DDERR_INVALIDPARAMS;
    Surf *t = surf_from(s);
    LOCK();
    if (d->recording && d->rec) { d->rec->tex_mask[st] = 1; d->rec->tex[st] = t; UNLOCK(); return D3D_OK; }
    if (t == d->tex[st]) { UNLOCK(); return D3D_OK; }
    if (t) IDirectDrawSurface7_AddRef(s);
    if (d->tex[st]) IDirectDrawSurface7_Release((IDirectDrawSurface7 *)d->tex[st]);
    d->tex[st] = t;
    if (t && t->kind != SK_TEX) UNIMPL("SetTexture with a non-texture surface");
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_GetTextureStageState(IDirect3DDevice7 *This, DWORD st, D3DTEXTURESTAGESTATETYPE t, LPDWORD v)
{
    if (st >= 8 || (unsigned)t >= 32 || !v) return DDERR_INVALIDPARAMS;
    *v = dev_from(This)->tss[st][t];
    return D3D_OK;
}

static HRESULT WINAPI v_SetTextureStageState(IDirect3DDevice7 *This, DWORD st, D3DTEXTURESTAGESTATETYPE t, DWORD v)
{
    Dev *d = dev_from(This);
    if (st >= 8 || (unsigned)t >= 32) return DDERR_INVALIDPARAMS;
    LOCK();
    if (d->recording && d->rec) { d->rec->tss_mask[st][t] = 1; d->rec->tss[st][t] = v; }
    else {
        if (t == D3DTSS_ADDRESS) { d->tss[st][D3DTSS_ADDRESSU] = d->tss[st][D3DTSS_ADDRESSV] = v; }
        d->tss[st][t] = v;
        if (t == D3DTSS_TEXCOORDINDEX || t == D3DTSS_TEXTURETRANSFORMFLAGS) d->vs_dirty = 1;
    }
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_ValidateDevice(IDirect3DDevice7 *This, LPDWORD n) { (void)This; if (n) *n = 1; return D3D_OK; }

static HRESULT WINAPI v_Load(IDirect3DDevice7 *This, IDirectDrawSurface7 *dst, LPPOINT pt, IDirectDrawSurface7 *src, LPRECT r, DWORD f)
{
    Surf *d = surf_from(dst), *s = surf_from(src);
    (void)This; (void)pt; (void)r; (void)f;
    TRACE("Device::Load");
    if (!d || !s) return DDERR_INVALIDPARAMS;
    LOCK();
    for (Surf *a = d->root, *b = s->root; a && b; a = a->next, b = b->next) {
        if (!b->mem || !a->mem) continue;
        int w = a->w < b->w ? a->w : b->w, h = a->h < b->h ? a->h : b->h;
        DWORD *row = malloc((size_t)w * 4);
        for (int y = 0; y < h && row; y++) {
            convert_row_to_bgra(b->fmt, b->mem + (size_t)y * b->pitch, row, w, NULL);
            convert_row_from_bgra(a->fmt, row, a->mem + (size_t)y * a->pitch, w);
        }
        free(row);
        a->dirty = 1;
    }
    if (s->root->has_ckey) for (Surf *a = d->root; a; a = a->next) { a->has_ckey = 1; a->ckey_lo = s->root->ckey_lo; a->ckey_hi = s->root->ckey_hi; }
    UNLOCK();
    return D3D_OK;
}

static HRESULT WINAPI v_LightEnable(IDirect3DDevice7 *This, DWORD i, BOOL on)
{
    Dev *d = dev_from(This);
    if (i >= MAX_LIGHTS) return DDERR_INVALIDPARAMS;
    LOCK();
    if (!d->light_set[i]) {
        memset(&d->light[i], 0, sizeof d->light[i]);
        d->light[i].dltType = D3DLIGHT_DIRECTIONAL;
        d->light[i].dcvDiffuse.r = d->light[i].dcvDiffuse.g = d->light[i].dcvDiffuse.b = 1.0f;
        d->light[i].dvDirection.z = 1.0f;
        d->light_set[i] = 1;
    }
    d->light_on[i] = on ? 1 : 0;
    d->vs_dirty = 1;
    UNLOCK();
    return D3D_OK;
}
static HRESULT WINAPI v_GetLightEnable(IDirect3DDevice7 *This, DWORD i, BOOL *on)
{
    if (i >= MAX_LIGHTS || !on) return DDERR_INVALIDPARAMS;
    *on = dev_from(This)->light_on[i];
    return D3D_OK;
}
static HRESULT WINAPI v_SetClipPlane(IDirect3DDevice7 *This, DWORD i, D3DVALUE *p) { (void)This; (void)i; (void)p; UNIMPL("SetClipPlane"); return D3D_OK; }
static HRESULT WINAPI v_GetClipPlane(IDirect3DDevice7 *This, DWORD i, D3DVALUE *p) { (void)This; (void)i; if (p) memset(p, 0, 16); return D3D_OK; }
static HRESULT WINAPI v_GetInfo(IDirect3DDevice7 *This, DWORD id, LPVOID p, DWORD n) { (void)This; (void)id; (void)p; (void)n; return S_FALSE; }

static IDirect3DDevice7Vtbl dev_vtbl = {
    v_QueryInterface, v_AddRef, v_Release, v_GetCaps, v_EnumTextureFormats, v_BeginScene, v_EndScene, v_GetDirect3D,
    v_SetRenderTarget, v_GetRenderTarget, v_Clear, v_SetTransform, v_GetTransform, v_SetViewport, v_MultiplyTransform,
    v_GetViewport, v_SetMaterial, v_GetMaterial, v_SetLight, v_GetLight, v_SetRenderState, v_GetRenderState,
    v_BeginStateBlock, v_EndStateBlock, v_PreLoad, v_DrawPrimitive, v_DrawIndexedPrimitive, v_SetClipStatus,
    v_GetClipStatus, v_DrawPrimitiveStrided, v_DrawIndexedPrimitiveStrided, v_DrawPrimitiveVB, v_DrawIndexedPrimitiveVB,
    v_ComputeSphereVisibility, v_GetTexture, v_SetTexture, v_GetTextureStageState, v_SetTextureStageState,
    v_ValidateDevice, v_ApplyStateBlock, v_CaptureStateBlock, v_DeleteStateBlock, v_CreateStateBlock, v_Load,
    v_LightEnable, v_GetLightEnable, v_SetClipPlane, v_GetClipPlane, v_GetInfo
};

/* ================================================================== vertex buffers */
static HRESULT WINAPI b_QueryInterface(IDirect3DVertexBuffer7 *This, REFIID iid, void **out)
{
    if (IsEqualGUID(iid, &IID_IUnknown) || IsEqualGUID(iid, &IID_IDirect3DVertexBuffer7)) {
        *out = This; IDirect3DVertexBuffer7_AddRef(This); return S_OK;
    }
    *out = NULL;
    return E_NOINTERFACE;
}
static ULONG WINAPI b_AddRef(IDirect3DVertexBuffer7 *This) { return (ULONG)InterlockedIncrement(&((VBuf *)This)->ref); }
static ULONG WINAPI b_Release(IDirect3DVertexBuffer7 *This)
{
    VBuf *b = (VBuf *)This;
    LONG n = InterlockedDecrement(&b->ref);
    if (!n) { free(b->mem); free(b); }
    return (ULONG)(n < 0 ? 0 : n);
}
static HRESULT WINAPI b_Lock(IDirect3DVertexBuffer7 *This, DWORD f, LPVOID *p, LPDWORD size)
{
    VBuf *b = (VBuf *)This;
    (void)f;
    if (!p) return DDERR_INVALIDPARAMS;
    *p = b->mem;
    if (size) *size = b->count * b->stride;
    b->locked++;
    return D3D_OK;
}
static HRESULT WINAPI b_Unlock(IDirect3DVertexBuffer7 *This) { VBuf *b = (VBuf *)This; if (b->locked) b->locked--; return D3D_OK; }

static HRESULT WINAPI b_ProcessVertices(IDirect3DVertexBuffer7 *This, DWORD op, DWORD di, DWORD n, LPDIRECT3DVERTEXBUFFER7 src,
                                        DWORD si, LPDIRECT3DDEVICE7 dev, DWORD f)
{
    VBuf *dst = (VBuf *)This, *s = (VBuf *)src;
    Dev *d = dev_from(dev);
    (void)f;
    TRACE("VertexBuffer::ProcessVertices");
    if (!s || !d || di + n > dst->count || si + n > s->count) return DDERR_INVALIDPARAMS;
    Layout Ls, Ld;
    fvf_layout(s->fvf, &Ls);
    fvf_layout(dst->fvf, &Ld);
    D3DMATRIX wv, m;
    mat_mul(&d->tr[0], &d->tr[1], &wv);
    mat_mul(&wv, &d->tr[2], &m);
    float vx = (float)d->vp.dwX, vy = (float)d->vp.dwY, vw = (float)d->vp.dwWidth, vh = (float)d->vp.dwHeight;
    for (DWORD i = 0; i < n; i++) {
        const BYTE *a = s->mem + (size_t)(si + i) * s->stride;
        BYTE *b = dst->mem + (size_t)(di + i) * dst->stride;
        const float *p = (const float *)a;
        float x = p[0], y = p[1], z = p[2];
        float cx = x * m._11 + y * m._21 + z * m._31 + m._41, cy = x * m._12 + y * m._22 + z * m._32 + m._42;
        float cz = x * m._13 + y * m._23 + z * m._33 + m._43, cw = x * m._14 + y * m._24 + z * m._34 + m._44;
        float *o = (float *)b;
        if (Ld.posn == 4 && (op & D3DVOP_TRANSFORM)) {
            float rhw = fabsf(cw) > 1e-20f ? 1.0f / cw : 1.0f;
            o[0] = vx + (cx * rhw + 1) * 0.5f * vw;
            o[1] = vy + (1 - cy * rhw) * 0.5f * vh;
            o[2] = d->vp.dvMinZ + cz * rhw * (d->vp.dvMaxZ - d->vp.dvMinZ);
            o[3] = rhw;
        } else memcpy(o, p, 12);
        if (Ld.dif >= 0) *(DWORD *)(b + Ld.dif) = Ls.dif >= 0 ? *(const DWORD *)(a + Ls.dif) : 0xffffffffu;
        if (Ld.spc >= 0) *(DWORD *)(b + Ld.spc) = Ls.spc >= 0 ? *(const DWORD *)(a + Ls.spc) : 0xff000000u;
        for (int t = 0; t < Ld.ntex; t++)
            if (t < Ls.ntex) memcpy(b + Ld.tex[t], a + Ls.tex[t], (size_t)(Ld.tsz[t] < Ls.tsz[t] ? Ld.tsz[t] : Ls.tsz[t]) * 4);
    }
    return D3D_OK;
}
static HRESULT WINAPI b_GetVertexBufferDesc(IDirect3DVertexBuffer7 *This, LPD3DVERTEXBUFFERDESC d)
{
    VBuf *b = (VBuf *)This;
    if (!d) return DDERR_INVALIDPARAMS;
    d->dwSize = sizeof *d;
    d->dwCaps = b->caps;
    d->dwFVF = b->fvf;
    d->dwNumVertices = b->count;
    return D3D_OK;
}
static HRESULT WINAPI b_Optimize(IDirect3DVertexBuffer7 *This, LPDIRECT3DDEVICE7 d, DWORD f) { (void)This; (void)d; (void)f; return D3D_OK; }
static HRESULT WINAPI b_ProcessVerticesStrided(IDirect3DVertexBuffer7 *This, DWORD op, DWORD di, DWORD n, LPD3DDRAWPRIMITIVESTRIDEDDATA s,
                                               DWORD fvf, LPDIRECT3DDEVICE7 dev, DWORD f)
{ (void)This; (void)op; (void)di; (void)n; (void)s; (void)fvf; (void)dev; (void)f; UNIMPL("ProcessVerticesStrided"); return D3D_OK; }

static IDirect3DVertexBuffer7Vtbl vb_vtbl = {
    b_QueryInterface, b_AddRef, b_Release, b_Lock, b_Unlock, b_ProcessVertices, b_GetVertexBufferDesc, b_Optimize,
    b_ProcessVerticesStrided
};

/* ================================================================== IDirect3D7 */
#define D3D_THIS DDraw *dd = DDRAW_OF_D3D(This)

static HRESULT WINAPI t_QueryInterface(IDirect3D7 *This, REFIID iid, void **out)
{
    D3D_THIS;
    return IDirectDraw7_QueryInterface((IDirectDraw7 *)dd, iid, out);
}
static ULONG WINAPI t_AddRef(IDirect3D7 *This) { D3D_THIS; return IDirectDraw7_AddRef((IDirectDraw7 *)dd); }
static ULONG WINAPI t_Release(IDirect3D7 *This) { D3D_THIS; return IDirectDraw7_Release((IDirectDraw7 *)dd); }

static HRESULT WINAPI t_EnumDevices(IDirect3D7 *This, LPD3DENUMDEVICESCALLBACK7 cb, LPVOID ctx)
{
    (void)This;
    TRACE("Direct3D::EnumDevices");
    if (!cb) return DDERR_INVALIDPARAMS;
    D3DDEVICEDESC7 c;
    fill_caps(&c, &IID_IDirect3DRGBDevice);
    c.dwDevCaps &= ~(D3DDEVCAPS_HWRASTERIZATION | D3DDEVCAPS_HWTRANSFORMANDLIGHT);
    if (cb("Microsoft Direct3D RGB Software Emulation", "RGB Emulation", &c, ctx) == D3DENUMRET_CANCEL) return D3D_OK;
    fill_caps(&c, &IID_IDirect3DHALDevice);
    c.dwDevCaps &= ~D3DDEVCAPS_HWTRANSFORMANDLIGHT;
    if (cb("Microsoft Direct3D Hardware acceleration through Direct3D HAL", "Direct3D HAL", &c, ctx) == D3DENUMRET_CANCEL) return D3D_OK;
    fill_caps(&c, &IID_IDirect3DTnLHalDevice);
    cb("Microsoft Direct3D Hardware Transform and Lighting acceleration capable device", "Direct3D T&L HAL", &c, ctx);
    return D3D_OK;
}

static HRESULT WINAPI t_CreateDevice(IDirect3D7 *This, REFCLSID cls, LPDIRECTDRAWSURFACE7 rt, LPDIRECT3DDEVICE7 *out)
{
    D3D_THIS;
    (void)cls;
    if (!out) return DDERR_INVALIDPARAMS;
    Surf *t = surf_from(rt);
    if (t && t->kind == SK_PRIMARY && t->next) t = t->next;
    LOCK();
    Dev *d = calloc(1, sizeof *d);
    d->lpVtbl = &dev_vtbl;
    d->ref = 1;
    d->dd = dd;
    d->rt = t;
    if (t) IDirectDrawSurface7_AddRef((IDirectDrawSurface7 *)t);
    set_defaults(d);
    g_dev = d;
    g_rebind = 1;
    UNLOCK();
    *out = (LPDIRECT3DDEVICE7)d;
    ee_log("Direct3D device created (render target %dx%d, z-buffer %s)", G.rt_w, G.rt_h, t && t->zbuf ? "yes" : "no");
    return D3D_OK;
}

static HRESULT WINAPI t_CreateVertexBuffer(IDirect3D7 *This, LPD3DVERTEXBUFFERDESC desc, LPDIRECT3DVERTEXBUFFER7 *out, DWORD f)
{
    (void)This; (void)f;
    if (!desc || !out) return DDERR_INVALIDPARAMS;
    Layout L;
    fvf_layout(desc->dwFVF, &L);
    VBuf *b = calloc(1, sizeof *b);
    b->lpVtbl = &vb_vtbl;
    b->ref = 1;
    b->fvf = desc->dwFVF;
    b->count = desc->dwNumVertices;
    b->stride = (DWORD)L.stride;
    b->caps = desc->dwCaps;
    b->mem = calloc(1, (size_t)b->count * b->stride + 16);
    *out = (LPDIRECT3DVERTEXBUFFER7)b;
    return D3D_OK;
}

static HRESULT WINAPI t_EnumZBufferFormats(IDirect3D7 *This, REFCLSID cls, LPD3DENUMPIXELFORMATSCALLBACK cb, LPVOID ctx)
{
    (void)This; (void)cls;
    if (!cb) return DDERR_INVALIDPARAMS;
    DDPIXELFORMAT pf;
    pf_from_fmt(FMT_Z16, &pf);
    if (cb(&pf, ctx) == D3DENUMRET_CANCEL) return D3D_OK;
    memset(&pf, 0, sizeof pf);
    pf.dwSize = sizeof pf; pf.dwFlags = DDPF_ZBUFFER; pf.dwZBufferBitDepth = 32; pf.dwZBitMask = 0xffffff00u;
    if (cb(&pf, ctx) == D3DENUMRET_CANCEL) return D3D_OK;
    pf_from_fmt(FMT_Z24S8, &pf);
    if (cb(&pf, ctx) == D3DENUMRET_CANCEL) return D3D_OK;
    pf_from_fmt(FMT_Z32, &pf);
    cb(&pf, ctx);
    return D3D_OK;
}

static HRESULT WINAPI t_EvictManagedTextures(IDirect3D7 *This) { (void)This; return D3D_OK; }

IDirect3D7Vtbl d3d7_vtbl = {
    t_QueryInterface, t_AddRef, t_Release, t_EnumDevices, t_CreateDevice, t_CreateVertexBuffer, t_EnumZBufferFormats,
    t_EvictManagedTextures
};

HRESULT d3d7_query(DDraw *dd, REFIID iid, void **out)
{
    (void)iid;
    *out = &dd->d3dVtbl;
    IDirectDraw7_AddRef((IDirectDraw7 *)dd);
    return S_OK;
}
