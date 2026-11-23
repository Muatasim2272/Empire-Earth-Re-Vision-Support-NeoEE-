/*
 * EE2K Renderer, stage 2: DirectDraw 7 / Direct3D 7 implemented on Direct3D 11.
 *
 * The original "Direct3D Hardware TnL" plugin (a private copy, EE2K\ee2k_tnl_base.dll) still does
 * all of the game-side work. Its three DDRAW.dll imports are pointed at this backend, so every
 * DirectDraw / Direct3D 7 object it creates is ours and is drawn with Direct3D 11:
 *   - surfaces, textures and mip chains live in system memory and are uploaded on change
 *   - the fixed-function pipeline (transforms, lights, fog, texture stages, alpha test) runs in
 *     two HLSL shaders compiled at start-up
 *   - the game renders into an off-screen target of its own resolution; Flip() scales it onto a
 *     borderless full-screen window (no real display-mode changes, instant Alt+Tab)
 * No dgVoodoo or other wrapper is needed with this backend.
 */
#ifndef EE2K_D3D11_BACKEND_H
#define EE2K_D3D11_BACKEND_H

#define CINTERFACE
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#define D3DCOLORVALUE_DEFINED            /* d3dtypes.h already has it */
#include <d3d11.h>
#include <dxgi.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

/* ---- shared with ee2k_renderer.c */
void ee_log(const char *fmt, ...);
extern char g_dir[MAX_PATH];
const char *ee_regkey(void);              /* 3.5: the game's registry key (GOG / Gold or NeoEE) */

typedef struct {
    int backend;           /* 0 classic (original DirectDraw), 1 Direct3D 11 */
    int vsync;             /* -1 follow the game, 0 off, 1 on */
    int scaling;           /* 0 keep aspect, 1 stretch, 2 integer */
    int window;            /* 3.6: 1 = play in a window (not over the whole screen) */
    int window_pct;        /* 3.6: the window's height in percent of the screen's free area */
    int sharp;             /* 1 = point-sample when the scale is a whole number */
    int anisotropy;
    int trilinear;
    float lod_bias;
    float sun, ambient;
    int specular;
    float spec_power;
    int debug;             /* 1 = log first calls of every API method */
    int force32;           /* report only 32-bit texture formats */
    int msaa;              /* stage 5: multisampling sample count (0 = off) */
    int a2c;               /* stage 5: alpha to coverage for cut-out leaves */
    int hud_skip_test;     /* debug: leave out the unit panel in 4 of 6 frames, like the game at high frame rates */
    int hud_protect;       /* v2.7.3: keep the 3D view off the whole EE2K unit panel */
    int text_light;        /* v2.7.2: dark text on a dark panel is drawn light */
    int dialog_skin;       /* v2.7.1/2.7.2: message boxes, tooltips and controls in navy and cyan */
    int text_mode;         /* 0 original GDI pixels, 1 smooth (grayscale), 2 ClearType */
    float text_contrast;   /* >1 = bolder, crisper edges */
    char font_replace[128];/* "Tahoma:Segoe UI,Arial:Segoe UI" (empty = game fonts) */
    /* stage 3: shadows and lighting */
    int shadows;           /* 1 = shadow-mapped sun shadows for units, buildings and trees */
    float shadow_strength; /* 0..1 darkness of a full shadow */
    int shadow_map;        /* shadow map size (1024..4096) */
    int shadow_soft;       /* 0 hard, 1 soft, 2 softer */
    float blob_alpha;      /* strength of the game's round blob shadows when real shadows are on (0 = off, 1 = original) */
    int sun_fixed;         /* 1 = sun_az / sun_el from the ini instead of the game's light */
    float sun_az, sun_el;  /* degrees */
    float sun_min_el;      /* auto sun: lowest sun height in degrees (the game sets 27 in some scenarios) */
    int ao;                /* 1 = screen-space ambient occlusion */
    float ao_strength;
    int trace_blits;       /* debug: log every surface operation of 6 frames from this frame on */
    /* stage 6 (2.8): the look of the 3D world */
    int post;              /* 1 = bloom, epoch colour, haze and weather */
    float epoch_look;      /* 0..1.5 strength of the colour per epoch */
    float bloom;           /* glow strength (0 = off) */
    float haze;            /* distance haze strength (0 = off) */
    float mist;            /* 3.9.1: low mist in the hollows (0 = off) */
    int weather;           /* -1 auto, 0 off, 1 snow, 2 rain */
    float weather_amount;
    int pixel_light;       /* 1 = units and buildings lit per pixel */
    float highlights;      /* sun highlights on lit objects (0 = off) */
    int fps_limit;         /* 2.8.1: highest frame rate (0 = no limit) */
    int fps_counter;       /* 2.8.1: show the frame rate in a corner */
    int water;             /* 1 = waves, reflections and shore foam on water */
    float water_amount, water_reflect, water_foam;
    /* 3.3: more of the world look */
    float fire_light;      /* fires and explosions light up what is around them (0 = off) */
    float heat_shimmer;    /* the air above fires shimmers (0 = off) */
    int soft_particles;    /* 1 = smoke and flames fade out where they meet the ground */
    float wind;            /* trees move in the wind (0 = off) */
    float cloud_shadows;   /* cloud shadows drift across the map (0 = off) */
    int ground_weather;    /* 1 = snow settles on roofs, trees and rocks; the ground gets wet in the rain */
    float terrain_detail;  /* bumps on the ground, lit by the sun (0 = off) */
} ee2k_cfg_t;
extern ee2k_cfg_t cfg;

/* entry points used by ee2k_renderer.c */
int ee2k_d3d11_available(void);
void ee2k_d3d11_patch_imports(HMODULE base);

/* ---- internal */
#define LOCK() EnterCriticalSection(&G.cs)
#define UNLOCK() LeaveCriticalSection(&G.cs)

enum { FMT_UNKNOWN, FMT_X8R8G8B8, FMT_A8R8G8B8, FMT_R5G6B5, FMT_X1R5G5B5, FMT_A1R5G5B5, FMT_A4R4G4B4,
       FMT_R8G8B8, FMT_P8, FMT_L8, FMT_A8, FMT_Z16, FMT_Z24S8, FMT_Z32, FMT_X4R4G4B4 };

enum { SK_PRIMARY = 1, SK_BACK, SK_ZBUF, SK_TEX, SK_PLAIN };

typedef struct Surf Surf;
typedef struct DDraw DDraw;
typedef struct Dev Dev;

struct Surf {
    IDirectDrawSurface7Vtbl *lpVtbl;
    IDirectDrawGammaControlVtbl *gammaVtbl;   /* QueryInterface(IID_IDirectDrawGammaControl) on the primary */
    LONG ref;
    Surf *root;               /* owner of the reference count (level 0 / primary) */
    DDraw *dd;
    int kind;
    DWORD caps, caps2;
    int w, h, fmt, bpp, pitch;
    BYTE *mem;                /* system-memory pixels (textures, plain surfaces, locked back buffer) */
    int own_mem;
    int level, levels;
    Surf *next;               /* next mip level, or the back buffer of a primary */
    Surf *zbuf;               /* z-buffer attached to a back buffer */
    int dirty;                /* system memory changed: upload before use */
    int gpu_newer;            /* plain surface: the GPU copy is newer than system memory */
    int locked;
    int lock_rect_set;
    RECT lock_rect;
    int has_ckey;
    DWORD ckey_lo, ckey_hi;
    HDC dc;
    HBITMAP dib, old_bmp;
    void *dib_bits;
    DWORD uniq;
    LONG priority;
    /* Direct3D 11 (level 0 owns them) */
    ID3D11Texture2D *tex;
    ID3D11ShaderResourceView *srv;
    int tex_w, tex_h, tex_levels;
    int keyed;                /* uploaded with colour-key pixels made transparent */
    int blob;                 /* stage 3: a small all-black, partly transparent texture = a blob shadow */
    int minimap;              /* 3.9: the game's minimap (128 x 128): shown from a 4x sharper copy */
    int hd;                   /* 3.9: shown as a sharper picture from EE2K\hd (dd_main.c hd_swap) */
    double mm_t;              /* 3.9: when that copy was last made */
    int avg_ok;               /* stage 6: average colour of level 0 (ground textures: the map's climate) */
    float avg[3];
    DDSURFACEDESC2 desc;
};

struct DDraw {
    IDirectDraw7Vtbl *lpVtbl;
    IDirect3D7Vtbl *d3dVtbl;
    LONG ref;
    HWND hwnd;
    DWORD coop;
    int mode_w, mode_h, mode_bpp;
    Surf *primary;
};

typedef struct {
    IDirect3DVertexBuffer7Vtbl *lpVtbl;
    LONG ref;
    DWORD fvf, count, stride, caps;
    BYTE *mem;
    int locked;
} VBuf;

typedef struct {
    IDirectDrawClipperVtbl *lpVtbl;
    LONG ref;
    HWND hwnd;
} Clip;

/* backend-wide Direct3D 11 state */
typedef struct {
    CRITICAL_SECTION cs;
    int ready;
    ID3D11Device *dev;
    ID3D11DeviceContext *ctx;
    D3D_FEATURE_LEVEL fl;
    IDXGIFactory *factory;
    IDXGISwapChain *sc;
    int sc_flip;              /* flip-model swap chain */
    int sc_tear;              /* 3.8: the flip model may show a frame at once (vsync off, no DWM wait) */
    int sc_w, sc_h;
    HWND sc_hwnd;
    ID3D11RenderTargetView *sc_rtv;
    /* the game's back buffer */
    int rt_w, rt_h;
    ID3D11Texture2D *rt;
    ID3D11RenderTargetView *rtv;
    ID3D11ShaderResourceView *rt_srv;
    /* the front buffer: Flip shows the back buffer and then swaps the two, as real page flipping
       does - the game's cursor thread draws on the front buffer between frames and the main
       thread relies on finding that drawing in the back buffer after the next flip */
    ID3D11Texture2D *fr;
    ID3D11RenderTargetView *fr_rtv;
    ID3D11ShaderResourceView *fr_srv;
    double last_present;      /* ee_now() of the last frame the game presented */
    ID3D11Texture2D *ds;
    ID3D11DepthStencilView *dsv;
    /* stage 5: multisampled colour + depth of the 3D sections (msaa.c) */
    ID3D11Texture2D *ms_rt;
    ID3D11RenderTargetView *ms_rtv;
    ID3D11Texture2D *ms_ds;
    ID3D11DepthStencilView *ms_dsv;
    ID3D11Texture2D *staging;
    /* shaders */
    ID3D11VertexShader *vs, *vs_present, *vs_quad;
    ID3D11PixelShader *ps, *ps_present, *ps_quad, *ps_copy;
    ID3D11InputLayout *il;
    ID3D11Buffer *vcb, *pcb, *qcb;
    ID3D11Buffer *ring_vb, *ring_ib;
    UINT ring_vb_pos, ring_ib_pos;
    ID3D11SamplerState *smp_linear, *smp_point;
    ID3D11BlendState *bs_opaque;
    ID3D11DepthStencilState *dss_off;
    ID3D11RasterizerState *rs_plain;
    ID3D11Texture1D *gamma_tex;
    ID3D11ShaderResourceView *gamma_srv;
    int gamma_on;
    /* desktop */
    RECT mon;
    WNDPROC old_proc;
    HWND sub_hwnd;
    DWORD frames;
    /* GDI drawing on the back buffer (the game's text): a DIB overlay composited on ReleaseDC */
    ID3D11Texture2D *ovl;
    ID3D11ShaderResourceView *ovl_srv;
    int ovl_w, ovl_h;
    HDC bdc;
    HBITMAP bdib, bold;
    DWORD *bbits;
    int bw, bh;
    RECT bdirty;
    ID3D11BlendState *bs_alpha;
    /* stage 3: linear view-space depth of the 3D view (second render target) */
    ID3D11Texture2D *lz;
    ID3D11RenderTargetView *lz_rtv;
    ID3D11ShaderResourceView *lz_srv;
    ID3D11Texture2D *ln;                  /* view-space surface normal (x, y) of the same pixels */
    ID3D11RenderTargetView *ln_rtv;
    ID3D11ShaderResourceView *ln_srv;
    ID3D11Texture2D *lw;                  /* stage 6: view-space depth of the water surface (0 = no water) */
    ID3D11RenderTargetView *lw_rtv;
    ID3D11ShaderResourceView *lw_srv;
    char adapter[128];
    UINT vendor, device_id;
    SIZE_T vram;
} Backend;
extern Backend G;

/* timing (Debug TraceCalls=1): 0 draw, 1 upload, 2 gdi overlay, 3 present, 4 blit, 5 lock */
extern double g_tm[8];
extern long g_cnt[8];
double ee_now(void);
#define TM_BEGIN double tm_t0_ = cfg.debug ? ee_now() : 0
#define TM_END(i) do { if (cfg.debug) { g_tm[i] += ee_now() - tm_t0_; g_cnt[i]++; } } while (0)

/* canonical vertex fed to the vertex shader */
typedef struct {
    float pos[4];
    float nrm[3];
    DWORD diff, spec;
    float tex[4][2];
} CVert;

/* dd_main.c */
extern IDirectDrawSurface7Vtbl surf_vtbl;
Surf *surf_from(IDirectDrawSurface7 *p);
int backend_init(void);
int backend_set_mode(DDraw *dd, int w, int h);
void backend_present(int interval);
void surf_upload(Surf *s);
void surf_readback(Surf *s);
void surf_readback_rect(Surf *s, const RECT *r);
int fmt_from_pf(const DDPIXELFORMAT *pf);
void pf_from_fmt(int fmt, DDPIXELFORMAT *pf);
int fmt_bpp(int fmt);
void convert_row_to_bgra(int fmt, const BYTE *src, DWORD *dst, int n, const Surf *ck);
void convert_row_from_bgra(int fmt, const DWORD *src, BYTE *dst, int n);
HRESULT d3d7_query(DDraw *dd, REFIID iid, void **out);

/* text.c (stage 4) */
void text_init(HMODULE base);
void text_session_begin(HDC dc);
void text_session_end(void);
int ee_patch_iat(HMODULE mod, const char *dll, const char *fn, void *repl);

/* msaa.c (stage 5) */
extern int g_msaa;
int ui_on_parchment(const RECT *r);
void msaa_set_mode(int w, int h);
void msaa_release(void);
int msaa_active(void);
ID3D11RenderTargetView *active_rtv(void);
void msaa_begin(void);
void msaa_end(void);

/* shadow.c (stage 3) */
void shadow_flush_3d(void);
void shadow_set_mode(int w, int h);
void shadow_release(void);
void shadow_lz_clear(const RECT *r);
void shadow_caster(const BYTE *v, int stride, const D3DMATRIX *wv, const D3DMATRIX *proj, int base, int nv, int io, int nidx,
                   D3D11_PRIMITIVE_TOPOLOGY topo, ID3D11ShaderResourceView *srv, float aref);
void shadow_receiver(const BYTE *v, int stride, int nv, const D3DMATRIX *wv, const D3DMATRIX *proj, const D3DVIEWPORT7 *vp);
void shadow_sun(const float dir[3], const D3DMATRIX *view);
int shadow_pending(void);
void shadow_flush(void);
void shadow_frame_end(void);
extern int g_shadow_bypass;

/* post.c (stage 6) */
int post_enabled(void);
void post_apply(void);
void post_release(void);
int post_note_text(const char *s, int x, int y);
void post_note_ground(const Surf *t, int nv);
extern int g_epoch;
extern int g_world_off;
int post_is_water(const Surf *t);
int shadow_sun_view(float out[3]);

/* d3d_device.c */
void device_frame_end(void);
int dump_frame_active(void);
int trace_blits_now(void);
DWORD dump_frame_no(void);
void dump_rt(const char *name);
void dump_texture(ID3D11Texture2D *src, const char *name, int kind);
void dump_bmp(const char *name, const DWORD *px, int w, int h, int pitch_px);
void text_draw_batch(ID3D11Buffer *vb, UINT n, ID3D11ShaderResourceView *srv, int dark);
extern IDirect3D7Vtbl d3d7_vtbl;
int device_shaders_init(void);
void device_invalidate_rt(void);
void quad_draw(ID3D11ShaderResourceView *srv, const RECT *dst, const RECT *src, int sw, int sh, int linear,
               int dst_w, int dst_h, const float *color);

#define DDRAW_OF_D3D(p) ((DDraw *)((char *)(p) - offsetof(DDraw, d3dVtbl)))
#define SURF_OF_GAMMA(p) ((Surf *)((char *)(p) - offsetof(Surf, gammaVtbl)))

/* panel.c (3.1): the settings panel inside the game (F12) */
extern HWND g_panel_hwnd;
void panel_poll(void);
void panel_apply_pending(void);
void panel_draw(int W, int H);
/* net.c (3.4) */
void net_poll(void);
int net_role(void);                      /* 0 no network game, 1 this PC hosts, 2 client */
void toast_show(const wchar_t *line1, const wchar_t *line2, double ms);
void toast_draw(int W, int H);
void toast_release(void);
void panel_release(void);
int panel_is_open(void);
#define SAFE_RELEASE(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = NULL; } } while (0)

/* first-call tracing (Debug=1 in the ini) */
#define TRACE(name) do { static LONG n_; if (cfg.debug && InterlockedIncrement(&n_) <= 3) ee_log("call %s", name); } while (0)
#define UNIMPL(name) do { static LONG n_; if (InterlockedIncrement(&n_) <= 2) ee_log("not implemented: %s", name); } while (0)

#endif
