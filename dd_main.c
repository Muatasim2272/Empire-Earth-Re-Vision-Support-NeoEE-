/*
 * EE2K Renderer stage 2 - DirectDraw 7 on Direct3D 11: the DirectDraw object, surfaces, pixel
 * formats, the window and presenting. See d3d11_backend.h for the overview.
 */
#include "d3d11_backend.h"
#include <mmsystem.h>
#include <dxgi1_5.h>
#include <stddef.h>

Backend G;
double g_tm[8];
long g_cnt[8];
double ee_now(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}

/* ================================================================== pixel formats */
int fmt_bpp(int f)
{
    switch (f) {
    case FMT_X8R8G8B8: case FMT_A8R8G8B8: case FMT_Z24S8: case FMT_Z32: return 32;
    case FMT_R8G8B8: return 24;
    case FMT_P8: case FMT_L8: case FMT_A8: return 8;
    default: return 16;
    }
}

int fmt_from_pf(const DDPIXELFORMAT *pf)
{
    if (!pf) return FMT_UNKNOWN;
    if (pf->dwFlags & DDPF_ZBUFFER) {
        if (pf->dwZBufferBitDepth == 16) return FMT_Z16;
        if (pf->dwZBufferBitDepth == 32 && !(pf->dwFlags & DDPF_STENCILBUFFER) && pf->dwZBitMask == 0xffffffffu)
            return FMT_Z32;
        return FMT_Z24S8;
    }
    if (pf->dwFlags & DDPF_PALETTEINDEXED8) return FMT_P8;
    if (pf->dwFlags & DDPF_RGB) {
        int alpha = (pf->dwFlags & DDPF_ALPHAPIXELS) && pf->dwRGBAlphaBitMask;
        switch (pf->dwRGBBitCount) {
        case 32: return alpha ? FMT_A8R8G8B8 : FMT_X8R8G8B8;
        case 24: return FMT_R8G8B8;
        case 16:
            if (pf->dwGBitMask == 0x07e0) return FMT_R5G6B5;
            if (pf->dwGBitMask == 0x03e0) return alpha ? FMT_A1R5G5B5 : FMT_X1R5G5B5;
            if (pf->dwGBitMask == 0x00f0) return alpha ? FMT_A4R4G4B4 : FMT_X4R4G4B4;
            return FMT_R5G6B5;
        }
    }
    if (pf->dwFlags & DDPF_LUMINANCE) return FMT_L8;
    if (pf->dwFlags & DDPF_ALPHA) return FMT_A8;
    return FMT_UNKNOWN;
}

void pf_from_fmt(int f, DDPIXELFORMAT *pf)
{
    memset(pf, 0, sizeof *pf);
    pf->dwSize = sizeof *pf;
    switch (f) {
    case FMT_A8R8G8B8:
        pf->dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS; pf->dwRGBBitCount = 32;
        pf->dwRBitMask = 0xff0000; pf->dwGBitMask = 0xff00; pf->dwBBitMask = 0xff; pf->dwRGBAlphaBitMask = 0xff000000u;
        break;
    case FMT_X8R8G8B8:
        pf->dwFlags = DDPF_RGB; pf->dwRGBBitCount = 32;
        pf->dwRBitMask = 0xff0000; pf->dwGBitMask = 0xff00; pf->dwBBitMask = 0xff;
        break;
    case FMT_R8G8B8:
        pf->dwFlags = DDPF_RGB; pf->dwRGBBitCount = 24;
        pf->dwRBitMask = 0xff0000; pf->dwGBitMask = 0xff00; pf->dwBBitMask = 0xff;
        break;
    case FMT_R5G6B5:
        pf->dwFlags = DDPF_RGB; pf->dwRGBBitCount = 16;
        pf->dwRBitMask = 0xf800; pf->dwGBitMask = 0x07e0; pf->dwBBitMask = 0x001f;
        break;
    case FMT_X1R5G5B5:
        pf->dwFlags = DDPF_RGB; pf->dwRGBBitCount = 16;
        pf->dwRBitMask = 0x7c00; pf->dwGBitMask = 0x03e0; pf->dwBBitMask = 0x001f;
        break;
    case FMT_A1R5G5B5:
        pf->dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS; pf->dwRGBBitCount = 16;
        pf->dwRBitMask = 0x7c00; pf->dwGBitMask = 0x03e0; pf->dwBBitMask = 0x001f; pf->dwRGBAlphaBitMask = 0x8000;
        break;
    case FMT_A4R4G4B4:
        pf->dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS; pf->dwRGBBitCount = 16;
        pf->dwRBitMask = 0x0f00; pf->dwGBitMask = 0x00f0; pf->dwBBitMask = 0x000f; pf->dwRGBAlphaBitMask = 0xf000;
        break;
    case FMT_X4R4G4B4:
        pf->dwFlags = DDPF_RGB; pf->dwRGBBitCount = 16;
        pf->dwRBitMask = 0x0f00; pf->dwGBitMask = 0x00f0; pf->dwBBitMask = 0x000f;
        break;
    case FMT_P8:
        pf->dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8; pf->dwRGBBitCount = 8;
        break;
    case FMT_L8:
        pf->dwFlags = DDPF_LUMINANCE; pf->dwLuminanceBitCount = 8; pf->dwLuminanceBitMask = 0xff;
        break;
    case FMT_A8:
        pf->dwFlags = DDPF_ALPHA; pf->dwAlphaBitDepth = 8;
        break;
    case FMT_Z16:
        pf->dwFlags = DDPF_ZBUFFER; pf->dwZBufferBitDepth = 16; pf->dwZBitMask = 0xffff;
        break;
    case FMT_Z32:
        pf->dwFlags = DDPF_ZBUFFER; pf->dwZBufferBitDepth = 32; pf->dwZBitMask = 0xffffffffu;
        break;
    case FMT_Z24S8:
        pf->dwFlags = DDPF_ZBUFFER | DDPF_STENCILBUFFER; pf->dwZBufferBitDepth = 32; pf->dwStencilBitDepth = 8;
        pf->dwZBitMask = 0xffffff00u; pf->dwStencilBitMask = 0xff;
        break;
    }
}

static inline DWORD x5(DWORD v) { return (v << 3) | (v >> 2); }
static inline DWORD x6(DWORD v) { return (v << 2) | (v >> 4); }

void convert_row_to_bgra(int fmt, const BYTE *src, DWORD *dst, int n, const Surf *ck)
{
    int key = ck && ck->has_ckey;
    DWORD lo = key ? ck->ckey_lo : 0, hi = key ? ck->ckey_hi : 0;
    for (int i = 0; i < n; i++) {
        DWORD raw, c;
        switch (fmt) {
        case FMT_A8R8G8B8: raw = ((const DWORD *)src)[i]; c = raw; break;
        case FMT_X8R8G8B8: raw = ((const DWORD *)src)[i] & 0xffffff; c = raw | 0xff000000u; break;
        case FMT_R8G8B8: raw = src[i * 3] | (src[i * 3 + 1] << 8) | (src[i * 3 + 2] << 16); c = raw | 0xff000000u; break;
        case FMT_R5G6B5: raw = ((const WORD *)src)[i];
            c = 0xff000000u | (x5(raw >> 11) << 16) | (x6((raw >> 5) & 63) << 8) | x5(raw & 31); break;
        case FMT_X1R5G5B5: raw = ((const WORD *)src)[i] & 0x7fff;
            c = 0xff000000u | (x5((raw >> 10) & 31) << 16) | (x5((raw >> 5) & 31) << 8) | x5(raw & 31); break;
        case FMT_A1R5G5B5: raw = ((const WORD *)src)[i];
            c = ((raw & 0x8000) ? 0xff000000u : 0) | (x5((raw >> 10) & 31) << 16) | (x5((raw >> 5) & 31) << 8) | x5(raw & 31); break;
        case FMT_A4R4G4B4: raw = ((const WORD *)src)[i];
            c = (((raw >> 12) & 15) * 0x11u << 24) | (((raw >> 8) & 15) * 0x11u << 16) | (((raw >> 4) & 15) * 0x11u << 8) | ((raw & 15) * 0x11u); break;
        case FMT_X4R4G4B4: raw = ((const WORD *)src)[i] & 0xfff;
            c = 0xff000000u | (((raw >> 8) & 15) * 0x11u << 16) | (((raw >> 4) & 15) * 0x11u << 8) | ((raw & 15) * 0x11u); break;
        case FMT_L8: raw = src[i]; c = 0xff000000u | raw * 0x010101u; break;
        case FMT_A8: raw = src[i]; c = (raw << 24) | 0xffffff; break;
        case FMT_P8: raw = src[i]; c = 0xff000000u | raw * 0x010101u; break;
        default: raw = 0; c = 0xffff00ffu; break;
        }
        if (key && raw >= lo && raw <= hi) c = 0;
        dst[i] = c;
    }
}

void convert_row_from_bgra(int fmt, const DWORD *src, BYTE *dst, int n)
{
    for (int i = 0; i < n; i++) {
        DWORD c = src[i], a = c >> 24, r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        switch (fmt) {
        case FMT_A8R8G8B8: case FMT_X8R8G8B8: ((DWORD *)dst)[i] = c; break;
        case FMT_R8G8B8: dst[i * 3] = b; dst[i * 3 + 1] = g; dst[i * 3 + 2] = r; break;
        case FMT_R5G6B5: ((WORD *)dst)[i] = (WORD)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)); break;
        case FMT_X1R5G5B5: ((WORD *)dst)[i] = (WORD)(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)); break;
        case FMT_A1R5G5B5: ((WORD *)dst)[i] = (WORD)(((a >> 7) << 15) | ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)); break;
        case FMT_A4R4G4B4: case FMT_X4R4G4B4:
            ((WORD *)dst)[i] = (WORD)(((a >> 4) << 12) | ((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4)); break;
        case FMT_L8: case FMT_P8: dst[i] = (BYTE)((r * 77 + g * 151 + b * 28) >> 8); break;
        case FMT_A8: dst[i] = (BYTE)a; break;
        }
    }
}

/* ================================================================== Direct3D 11 setup */
static void pick_monitor(HWND hwnd)
{
    MONITORINFO mi = { sizeof mi };
    HMONITOR m = MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY);
    if (GetMonitorInfoA(m, &mi)) G.mon = mi.rcMonitor;
    else SetRect(&G.mon, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
}

int backend_init(void)
{
    static int tried;
    if (G.ready) return 1;
    if (tried) return 0;
    tried = 1;
    InitializeCriticalSection(&G.cs);
    {   /* physical pixels on high-DPI desktops */
        HMODULE u = GetModuleHandleA("user32.dll");
        BOOL (WINAPI *aware)(void) = u ? (void *)GetProcAddress(u, "SetProcessDPIAware") : NULL;
        if (aware) aware();
    }
    D3D_FEATURE_LEVEL want[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    HRESULT hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, flags, want, 3, D3D11_SDK_VERSION,
                                   &G.dev, &G.fl, &G.ctx);
    if (FAILED(hr)) {
        ee_log("D3D11 hardware device failed (%08lx), trying WARP", hr);
        hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_WARP, NULL, flags, want, 3, D3D11_SDK_VERSION, &G.dev, &G.fl, &G.ctx);
    }
    if (FAILED(hr)) { ee_log("D3D11CreateDevice failed (%08lx): using the classic path", hr); return 0; }
    IDXGIDevice *xd = NULL;
    IDXGIAdapter *ad = NULL;
    if (SUCCEEDED(ID3D11Device_QueryInterface(G.dev, &IID_IDXGIDevice, (void **)&xd)) &&
        SUCCEEDED(IDXGIDevice_GetAdapter(xd, &ad))) {
        DXGI_ADAPTER_DESC d;
        if (SUCCEEDED(IDXGIAdapter_GetDesc(ad, &d))) {
            WideCharToMultiByte(CP_ACP, 0, d.Description, -1, G.adapter, sizeof G.adapter - 1, NULL, NULL);
            G.vendor = d.VendorId; G.device_id = d.DeviceId; G.vram = d.DedicatedVideoMemory;
        }
        IDXGIAdapter_GetParent(ad, &IID_IDXGIFactory, (void **)&G.factory);
    }
    SAFE_RELEASE(ad);
    SAFE_RELEASE(xd);
    if (!G.factory) { ee_log("no DXGI factory"); return 0; }
    if (!device_shaders_init()) { ee_log("shader set-up failed: using the classic path"); return 0; }
    pick_monitor(NULL);
    G.ready = 1;
    ee_log("Direct3D 11 backend ready: %s (feature level %x, %u MB)", G.adapter, G.fl, (unsigned)(G.vram >> 20));
    return 1;
}

static void fps_release(void);
static void release_rt(void)
{
    SAFE_RELEASE(G.rtv); SAFE_RELEASE(G.rt_srv); SAFE_RELEASE(G.rt);
    SAFE_RELEASE(G.fr_rtv); SAFE_RELEASE(G.fr_srv); SAFE_RELEASE(G.fr);
    SAFE_RELEASE(G.dsv); SAFE_RELEASE(G.ds); SAFE_RELEASE(G.staging);
    fps_release();
    panel_release();
    { extern void mi_release(void); mi_release(); }
    { extern void mi_army_release(void); mi_army_release(); }
    { extern void mi_topbar_release(void); mi_topbar_release(); }
    { extern void modes_release(void); modes_release(); }
    { extern void graphs_release(void); graphs_release(); }
    { extern void techtree_release(void); techtree_release(); }
    toast_release();
    shadow_release();
    msaa_release();
    post_release();
}

int backend_set_mode(DDraw *dd, int w, int h)
{
    (void)dd;
    if (w <= 0 || h <= 0) return 0;
    if (G.rt && G.rt_w == w && G.rt_h == h) return 1;
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 0, NULL, NULL);
    release_rt();
    D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    HRESULT hr = ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &G.rt);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateRenderTargetView(G.dev, (ID3D11Resource *)G.rt, NULL, &G.rtv);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)G.rt, NULL, &G.rt_srv);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &G.fr);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateRenderTargetView(G.dev, (ID3D11Resource *)G.fr, NULL, &G.fr_rtv);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)G.fr, NULL, &G.fr_srv);
    D3D11_TEXTURE2D_DESC dd2 = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                 D3D11_BIND_DEPTH_STENCIL, 0, 0 };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateTexture2D(G.dev, &dd2, NULL, &G.ds);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateDepthStencilView(G.dev, (ID3D11Resource *)G.ds, NULL, &G.dsv);
    if (FAILED(hr)) { ee_log("render target %dx%d failed (%08lx)", w, h, hr); release_rt(); return 0; }
    G.rt_w = w; G.rt_h = h;
    msaa_set_mode(w, h);                     /* before the shadow targets: they share its sample count */
    shadow_set_mode(w, h);
    float black[4] = { 0, 0, 0, 1 };
    ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.rtv, black);
    ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.fr_rtv, black);
    ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    device_invalidate_rt();
    ee_log("game resolution %dx%d", w, h);
    return 1;
}

/* ---- the window: borderless over the whole monitor while the game is full screen */
/* 3.6: window mode ([Renderer] Window=1): the game in a normal window with a title bar, WindowSize percent of
   the screen's free area high, in the screen's shape. The game still thinks it has the whole screen: its
   picture is scaled into the window. The window can be moved and minimised; the game's own attempts to
   cover the screen are turned back into the window's place and size. */
static RECT s_win;                            /* the window's place (outer rect) */
static void window_rect(HWND hwnd)
{
    MONITORINFO mi = { sizeof mi };
    HMONITOR m = MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY);
    RECT wa = G.mon;
    if (GetMonitorInfoA(m, &mi)) wa = mi.rcWork;
    int mw = G.mon.right - G.mon.left, mh = G.mon.bottom - G.mon.top;
    DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT fr = { 0, 0, 100, 100 };
    AdjustWindowRectEx(&fr, st, FALSE, 0);
    int extra_w = (fr.right - fr.left) - 100, extra_h = (fr.bottom - fr.top) - 100;
    int ah = (wa.bottom - wa.top) - extra_h, aw = (wa.right - wa.left) - extra_w;
    int ch = ah * cfg.window_pct / 100, cw = (int)((double)ch * mw / (mh ? mh : 1) + 0.5);
    if (cw > aw) { cw = aw; ch = (int)((double)cw * mh / (mw ? mw : 1) + 0.5); }
    int ow = cw + extra_w, oh = ch + extra_h;
    SetRect(&s_win, wa.left + (wa.right - wa.left - ow) / 2, wa.top + (wa.bottom - wa.top - oh) / 2, 0, 0);
    s_win.right = s_win.left + ow; s_win.bottom = s_win.top + oh;
}

static LRESULT CALLBACK sub_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    if (cfg.window && G.sub_hwnd == h) {
        if (m == WM_WINDOWPOSCHANGING && !IsIconic(h)) {
            WINDOWPOS *p = (WINDOWPOS *)lp;
            int ow = s_win.right - s_win.left, oh = s_win.bottom - s_win.top;
            if (!(p->flags & SWP_NOSIZE) && (p->cx != ow || p->cy != oh)) {      /* the game: back to the window */
                p->x = s_win.left; p->y = s_win.top; p->cx = ow; p->cy = oh;
                p->flags &= ~SWP_NOMOVE;
            }
            if (!(p->flags & SWP_NOZORDER) && p->hwndInsertAfter == HWND_TOPMOST) p->hwndInsertAfter = HWND_NOTOPMOST;
        } else if (m == WM_EXITSIZEMOVE || (m == WM_MOVE && !IsIconic(h))) {
            RECT r;
            if (GetWindowRect(h, &r) && r.right - r.left == s_win.right - s_win.left) s_win = r;   /* moved by the player */
        } else if (m == WM_STYLECHANGING && wp == (WPARAM)GWL_STYLE) {
            STYLESTRUCT *ss = (STYLESTRUCT *)lp;                                  /* keep the title bar */
            ss->styleNew = (ss->styleNew & ~(WS_POPUP | WS_THICKFRAME | WS_MAXIMIZEBOX)) | WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        } else if (m == WM_STYLECHANGING && wp == (WPARAM)GWL_EXSTYLE) {
            ((STYLESTRUCT *)lp)->styleNew &= ~WS_EX_TOPMOST;
        }
        return CallWindowProcA(G.old_proc, h, m, wp, lp);
    }
    if (m == WM_WINDOWPOSCHANGING && G.sc_hwnd == h && !IsIconic(h)) {
        WINDOWPOS *p = (WINDOWPOS *)lp;
        if ((!(p->flags & SWP_NOSIZE) || !(p->flags & SWP_NOMOVE)) && p->x > -30000) {
            p->x = G.mon.left; p->y = G.mon.top;
            p->cx = G.mon.right - G.mon.left; p->cy = G.mon.bottom - G.mon.top;
            p->flags &= ~(SWP_NOSIZE | SWP_NOMOVE);
        }
    }
    return CallWindowProcA(G.old_proc, h, m, wp, lp);
}

static void make_borderless(HWND hwnd)
{
    pick_monitor(hwnd);
    if (cfg.window) {                         /* 3.6: window mode */
        static int said;
        if (!G.old_proc || G.sub_hwnd != hwnd) {
            if (!s_win.right || G.sub_hwnd != hwnd) window_rect(hwnd);
            G.old_proc = (WNDPROC)SetWindowLongPtrA(hwnd, GWLP_WNDPROC, (LONG_PTR)sub_proc);
            G.sub_hwnd = hwnd;
        }
        LONG st = GetWindowLongA(hwnd, GWL_STYLE);
        SetWindowLongA(hwnd, GWL_STYLE, (st & ~(WS_POPUP | WS_THICKFRAME | WS_MAXIMIZEBOX)) | WS_OVERLAPPED | WS_CAPTION |
                       WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE);
        SetWindowLongA(hwnd, GWL_EXSTYLE, GetWindowLongA(hwnd, GWL_EXSTYLE) & ~WS_EX_TOPMOST);
        SetWindowPos(hwnd, HWND_NOTOPMOST, s_win.left, s_win.top, s_win.right - s_win.left, s_win.bottom - s_win.top,
                     SWP_SHOWWINDOW | SWP_FRAMECHANGED);
        if (!said++) ee_log("window mode: %ldx%ld window (WindowSize %d%%)", s_win.right - s_win.left, s_win.bottom - s_win.top, cfg.window_pct);
        return;
    }
    LONG st = GetWindowLongA(hwnd, GWL_STYLE);
    SetWindowLongA(hwnd, GWL_STYLE, (st & ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX))
                   | WS_POPUP | WS_VISIBLE);
    if (!G.old_proc || G.sub_hwnd != hwnd) {
        G.old_proc = (WNDPROC)SetWindowLongPtrA(hwnd, GWLP_WNDPROC, (LONG_PTR)sub_proc);
        G.sub_hwnd = hwnd;
    }
    SetWindowPos(hwnd, HWND_TOP, G.mon.left, G.mon.top, G.mon.right - G.mon.left, G.mon.bottom - G.mon.top,
                 SWP_SHOWWINDOW | SWP_FRAMECHANGED);
}

/* 3.5.1: on some PCs (seen with NeoEE) a window of another program or of a game add-on lies over the
   game's window; Windows then reports the flip-model pictures as "occluded" and shows none of them,
   and the game looks frozen. After 30 such pictures in a row the swap chain is made again in the
   older blit model, which Windows always shows. [Renderer] FlipModel=0 uses the blit model from the start. */
int g_no_flip = -1;
volatile LONG g_occluded_presents;
static int ensure_swapchain(HWND hwnd)
{
    if (g_no_flip < 0) {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        g_no_flip = !GetPrivateProfileIntA("Renderer", "FlipModel", 1, ini);
    }
    RECT rc;
    if (!hwnd) return 0;
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return 0;
    if (G.sc && G.sc_hwnd == hwnd) {
        if (w == G.sc_w && h == G.sc_h) return 1;
        SAFE_RELEASE(G.sc_rtv);
        if (FAILED(IDXGISwapChain_ResizeBuffers(G.sc, 0, (UINT)w, (UINT)h, DXGI_FORMAT_UNKNOWN,
                                                G.sc_tear ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0))) return 0;
    } else {
        SAFE_RELEASE(G.sc_rtv);
        SAFE_RELEASE(G.sc);
        DXGI_SWAP_CHAIN_DESC d;
        memset(&d, 0, sizeof d);
        d.BufferDesc.Width = (UINT)w; d.BufferDesc.Height = (UINT)h;
        d.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        d.OutputWindow = hwnd;
        d.Windowed = TRUE;
        d.BufferCount = 2;
        d.SwapEffect = 4;                       /* DXGI_SWAP_EFFECT_FLIP_DISCARD (Windows 10) */
        /* 3.5.1: blit model when [Renderer] FlipModel=0, or after the flip model's pictures were not shown */
        /* 3.8: smoother frames at high refresh rates. With the flip model Windows' desktop compositor waits for
           the next refresh even with vsync off, unless the swap chain allows tearing: then a frame shows as soon as
           it is ready (frame rate limits like 144 or 237 hold exactly). One frame at most is queued (less lag). */
        G.sc_tear = 0;
        if (!g_no_flip) {
            IDXGIFactory5 *f5 = NULL;
            BOOL tear = FALSE;
            if (SUCCEEDED(IDXGIFactory_QueryInterface(G.factory, &IID_IDXGIFactory5, (void **)&f5)) && f5) {
                if (SUCCEEDED(IDXGIFactory5_CheckFeatureSupport(f5, DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tear, sizeof tear)) && tear)
                    G.sc_tear = 1;
                IDXGIFactory5_Release(f5);
            }
            if (G.sc_tear) d.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
            static int lat;
            IDXGIDevice1 *d1 = NULL;
            if (!lat++ && SUCCEEDED(ID3D11Device_QueryInterface(G.dev, &IID_IDXGIDevice1, (void **)&d1)) && d1) {
                IDXGIDevice1_SetMaximumFrameLatency(d1, 1);
                IDXGIDevice1_Release(d1);
            }
        }
        HRESULT hr = g_no_flip ? E_FAIL : IDXGIFactory_CreateSwapChain(G.factory, (IUnknown *)G.dev, &d, &G.sc);
        if (FAILED(hr) && G.sc_tear) { G.sc_tear = 0; d.Flags = 0; hr = IDXGIFactory_CreateSwapChain(G.factory, (IUnknown *)G.dev, &d, &G.sc); }
        G.sc_flip = SUCCEEDED(hr);
        if (FAILED(hr)) {
            d.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
            d.BufferCount = 1;
            hr = IDXGIFactory_CreateSwapChain(G.factory, (IUnknown *)G.dev, &d, &G.sc);
        }
        if (FAILED(hr)) { ee_log("CreateSwapChain failed (%08lx)", hr); return 0; }
        IDXGIFactory_MakeWindowAssociation(G.factory, hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
        G.sc_hwnd = hwnd;
        ee_log("swap chain %dx%d on window %p (%s%s)", w, h, hwnd, G.sc_flip ? "flip model" : "blit model", G.sc_tear ? ", frames shown at once" : "");
    }
    ID3D11Texture2D *bb = NULL;
    if (FAILED(IDXGISwapChain_GetBuffer(G.sc, 0, &IID_ID3D11Texture2D, (void **)&bb))) return 0;
    HRESULT hr = ID3D11Device_CreateRenderTargetView(G.dev, (ID3D11Resource *)bb, NULL, &G.sc_rtv);
    ID3D11Texture2D_Release(bb);
    if (FAILED(hr)) return 0;
    G.sc_w = w; G.sc_h = h;
    return 1;
}

static DDraw *g_dd;           /* the live DirectDraw object (one per game) */

static void trace_trigger(void);

/* scale a game-resolution image onto the window and show it */
/* 2.8.1: the frame rate in the top-left corner of the screen (drawn on the window's picture only,
   never into the game's own buffers) */
static ID3D11Texture2D *g_fps_tex;
static ID3D11ShaderResourceView *g_fps_srv;
static int g_fps_w, g_fps_h, g_fps_shown = -1;
static double g_fps_value;

static void fps_release(void) { SAFE_RELEASE(g_fps_srv); SAFE_RELEASE(g_fps_tex); g_fps_w = g_fps_h = 0; }

static void fps_count(void)
{
    static double t0;
    static DWORD f0;
    double now = ee_now();
    if (!t0) { t0 = now; f0 = G.frames; return; }
    if (now - t0 >= 500.0) { g_fps_value = (G.frames - f0) * 1000.0 / (now - t0); t0 = now; f0 = G.frames; }
}

static void fps_overlay(int W, int H)
{
    float k = H / 1440.0f;
    if (k < 0.5f) k = 0.5f;
    int scale = k >= 0.75f ? 2 : 1;           /* the plate's edge width */
    int tw = (int)(150 * k) & ~1, th = (int)(36 * k);
    int val = (int)(g_fps_value + 0.5);
    if (!g_fps_tex || g_fps_w != tw || g_fps_h != th) {
        SAFE_RELEASE(g_fps_srv); SAFE_RELEASE(g_fps_tex);
        D3D11_TEXTURE2D_DESC td = { (UINT)tw, (UINT)th, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &g_fps_tex))) return;
        ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)g_fps_tex, NULL, &g_fps_srv);
        g_fps_w = tw; g_fps_h = th; g_fps_shown = -1;
    }
    if (val != g_fps_shown) {                 /* draw the number with GDI, then upload it */
        g_fps_shown = val;
        BITMAPINFO bi;
        memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = tw; bi.bmiHeader.biHeight = -th;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        void *bits = NULL;
        HDC dc = CreateCompatibleDC(NULL);
        HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
        if (!bm) { DeleteDC(dc); return; }
        HGDIOBJ ob = SelectObject(dc, bm);
        memset(bits, 0, (size_t)tw * th * 4);
        HFONT f = CreateFontA(-(int)(23 * k), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, "Segoe UI");
        HGDIOBJ of = SelectObject(dc, f);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        char txt[32];
        snprintf(txt, sizeof txt, "%d FPS", val);
        RECT r = { 0, 0, tw, th };
        DrawTextA(dc, txt, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        GdiFlush();
        SelectObject(dc, of); DeleteObject(f);
        DWORD *px = bits;
        for (int y = 0; y < th; y++)
            for (int x = 0; x < tw; x++) {
                DWORD c = px[y * tw + x];
                int a = (int)((c >> 16 & 255) * 30 + (c >> 8 & 255) * 59 + (c & 255) * 11) / 100;      /* text coverage */
                int edge = x < scale || y < scale || x >= tw - scale || y >= th - scale;
                /* navy plate (alpha 0.72) with a cyan edge, the text in light cyan */
                int br = edge ? 0x5d : 10, bg = edge ? 0xc8 : 20, bb = edge ? 0xd2 : 36, ba = edge ? 230 : 184;
                int R = br + (0xe6 - br) * a / 255, Gc = bg + (0xfa - bg) * a / 255, B = bb + (0xff - bb) * a / 255;
                int A = ba + (255 - ba) * a / 255;
                px[y * tw + x] = (DWORD)A << 24 | (DWORD)R << 16 | (DWORD)Gc << 8 | (DWORD)B;
            }
        ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)g_fps_tex, 0, NULL, bits, (UINT)tw * 4, 0);
        SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc);
    }
    int x0 = (int)(14 * k), y0 = (int)(52 * k);
    RECT d = { x0, y0, x0 + tw, y0 + th };
    quad_draw(g_fps_srv, &d, NULL, tw, th, 4, W, H, NULL);
}

RECT g_game_dst;
static int show_on_window(ID3D11ShaderResourceView *srv, int interval)
{
    if (!ensure_swapchain(g_dd->hwnd)) {
        static HWND said;                    /* 3.5.1: say once per window why nothing is shown */
        if (said != g_dd->hwnd) {
            RECT rc = { 0, 0, 0, 0 };
            said = g_dd->hwnd;
            GetClientRect(g_dd->hwnd, &rc);
            ee_log("picture not shown: no swap chain on window %p (%ldx%ld, visible %d)", (void *)g_dd->hwnd,
                   rc.right - rc.left, rc.bottom - rc.top, IsWindowVisible(g_dd->hwnd));
        }
        return 0;
    }
    float black[4] = { 0, 0, 0, 1 };
    ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.sc_rtv, black);
    RECT dst;
    int W = G.sc_w, H = G.sc_h, w = G.rt_w, h = G.rt_h;
    int linear = 1;
    if (cfg.scaling == 1) {
        SetRect(&dst, 0, 0, W, H);
    } else {
        double s = (double)W / w < (double)H / h ? (double)W / w : (double)H / h;
        if (cfg.scaling == 2 && s >= 1.0) s = floor(s);
        int dw = (int)(w * s + 0.5), dh = (int)(h * s + 0.5);
        SetRect(&dst, (W - dw) / 2, (H - dh) / 2, (W - dw) / 2 + dw, (H - dh) / 2 + dh);
        if (cfg.sharp && fabs(s - floor(s + 0.5)) < 1e-6) linear = 0;
    }
    g_game_dst = dst;                        /* 3.5: for the match report's button over the game's picture */
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &G.sc_rtv, NULL);
    quad_draw(srv, &dst, NULL, w, h, linear ? 2 : 0, W, H, NULL);   /* 2 = present (gamma) */
    if (cfg.fps_counter) fps_overlay(W, H);
    { extern void mi_army_draw(int, int, int); mi_army_draw(W, H, cfg.fps_counter); }   /* 3.8 */
    { extern void mi_alert_draw(int, int); mi_alert_draw(W, H); }                          /* 3.9 */
    toast_draw(W, H);                        /* 3.4: notices (router port, game speed set by the host) */
    panel_draw(W, H);
    ID3D11ShaderResourceView *none[2] = { NULL, NULL };
    ID3D11DeviceContext_PSSetShaderResources(G.ctx, 0, 2, none);
    HRESULT hr = IDXGISwapChain_Present(G.sc, (UINT)interval, interval == 0 && G.sc_tear ? DXGI_PRESENT_ALLOW_TEARING : 0);
    if (FAILED(hr)) {                        /* 3.5.1: every failure kind once (was: only in the first frames) */
        static HRESULT last;
        if (hr != last) { last = hr; ee_log("Present failed (%08lx) after %lu pictures", hr, (unsigned long)G.frames); }
    }
    {   /* 3.5.1: pictures Windows did not show (DXGI_STATUS_OCCLUDED) */
        static int run, said;
        if (hr == (HRESULT)0x087A0001L && !IsIconic(g_dd->hwnd)) {
            InterlockedIncrement(&g_occluded_presents);
            if (!said++) {
                extern void diag_windows_above(HWND);
                ee_log("Windows shows none of the pictures (occluded, %s model) - windows over the game:", G.sc_flip ? "flip" : "blit");
                diag_windows_above(g_dd->hwnd);
            }
            if (++run >= 30 && G.sc_flip) {
                ee_log("swap chain: the pictures were not shown 30 times in a row, now in the blit model");
                g_no_flip = 1;
                SAFE_RELEASE(G.sc_rtv);
                SAFE_RELEASE(G.sc);
                G.sc_hwnd = NULL;
                run = 0;
            }
        } else run = 0;
    }
    device_invalidate_rt();
    return 1;
}

/* the game's cursor thread moved the cursor on the front buffer: show it when the game itself is
   slow to present (at high frame rates the next frame shows it a few milliseconds later anyway) */
static void show_front(void)
{
    if (!g_dd || !g_dd->hwnd || !G.fr_srv) return;
    if (ee_now() - G.last_present < 12.0) return;
    show_on_window(G.fr_srv, 0);
}

void backend_present(int interval)
{
    if (!g_dd || !g_dd->hwnd || !G.rt) return;
    { extern void diag_start(void); diag_start(); }   /* 3.5.1: the freeze check */
    shadow_flush();
    g_panel_hwnd = g_dd->hwnd;
    panel_poll();                            /* 3.1: F12 settings panel */
    net_poll();                              /* 3.4: host / client, router port */
    { extern void lang_patch(void); lang_patch(); }
    { extern void mi_net_frame(void); mi_net_frame(); }
    { extern void mi_probe(void); mi_probe(); }
    { extern void graphs_frame(void); graphs_frame(); }   /* 3.5: the match report records the match */
    panel_apply_pending();
    TM_BEGIN;
    if (dump_frame_active()) { ee_log("Present"); dump_rt("dump_frame.bmp"); }
    trace_trigger();
    if (trace_blits_now() && G.frames < (DWORD)cfg.trace_blits + 2) { char nm[64]; snprintf(nm, sizeof nm, "dump_tb_%lu.bmp", G.frames); dump_rt(nm); }
    {   /* TraceCalls=2: frames +100 / +101 are saved drawn the original way (a) and with stage 3 (b) */
        DWORD lf = dump_frame_no();
        if (lf && G.frames == lf + 100) dump_rt("dump_a.bmp");
        if (lf && G.frames == lf + 101) dump_rt("dump_b.bmp");
        if (lf && G.frames == lf + 102) dump_rt("dump_c.bmp");
        if (lf && G.frames == lf + 103) dump_rt("dump_d.bmp");
    }
    fps_count();
    if (!show_on_window(G.rt_srv, interval)) return;
    G.last_present = ee_now();
    TM_END(3);
    device_frame_end();
    G.frames++;
    {   /* a = original, b = stage 3, c = shadows only, d = ambient occlusion only */
        DWORD lf = dump_frame_no();
        g_shadow_bypass = !lf ? 0 : G.frames == lf + 100 ? 1 : G.frames == lf + 102 ? 2 : G.frames == lf + 103 ? 3 : 0;
    }
    {
        static DWORD t0, f0;
        DWORD now = GetTickCount();
        if (!t0) { t0 = now; f0 = G.frames; }
        if (cfg.debug && now - t0 >= 10000) {
            DWORD nf = G.frames - f0 ? G.frames - f0 : 1;
            ee_log("%.1f frames/s at %dx%d (window %dx%d); ms per frame: draw %.1f (%ld), upload %.1f (%ld), gdi %.1f, present %.1f, blit %.1f (%ld), cpu blit/lock %.1f (%ld), gpu copy %.1f, keyed %.1f",
                   (G.frames - f0) * 1000.0 / (now - t0), G.rt_w, G.rt_h, G.sc_w, G.sc_h,
                   g_tm[0] / nf, g_cnt[0] / (long)nf, g_tm[1] / nf, g_cnt[1] / (long)nf, g_tm[2] / nf, g_tm[3] / nf,
                   g_tm[4] / nf, g_cnt[4] / (long)nf, g_tm[5] / nf, g_cnt[5] / (long)nf, g_tm[6] / nf, g_tm[7] / nf);
            memset(g_tm, 0, sizeof g_tm); memset(g_cnt, 0, sizeof g_cnt);
            t0 = now; f0 = G.frames;
        }
    }
    device_invalidate_rt();
}

/* ================================================================== surfaces */
static IDirectDrawGammaControlVtbl gamma_vtbl;

Surf *surf_from(IDirectDrawSurface7 *p)
{
    return p ? (Surf *)p : NULL;
}

static Surf *surf_new(DDraw *dd, int kind, int w, int h, int fmt)
{
    Surf *s = calloc(1, sizeof *s);
    s->lpVtbl = &surf_vtbl;
    s->gammaVtbl = &gamma_vtbl;
    s->ref = 1;
    s->root = s;
    s->dd = dd;
    s->kind = kind;
    s->w = w; s->h = h; s->fmt = fmt;
    s->bpp = fmt_bpp(fmt);
    s->pitch = ((w * s->bpp / 8) + 3) & ~3;
    s->levels = 1;
    s->uniq = 1;
    return s;
}

static int surf_alloc(Surf *s)
{
    if (s->mem) return 1;
    s->mem = calloc(1, (size_t)s->pitch * s->h + 16);
    s->own_mem = 1;
    return s->mem != NULL;
}

static void surf_free_chain(Surf *s)
{
    while (s) {
        Surf *n = s->next;
        if (s->dc && s->kind != SK_BACK) { SelectObject(s->dc, s->old_bmp); DeleteDC(s->dc); }
        if (s->dib) DeleteObject(s->dib);
        SAFE_RELEASE(s->srv);
        SAFE_RELEASE(s->tex);
        if (s->zbuf) { IDirectDrawSurface7 *z = (IDirectDrawSurface7 *)s->zbuf; s->zbuf = NULL; IDirectDrawSurface7_Release(z); }
        if (s->own_mem) free(s->mem);
        free(s);
        s = n;
    }
}

/* 3.9: the minimap. The game draws its map into a 128 x 128 texture and shows it about 410 pixels wide at
   2560 x 1440 (more at 4K): blurry. Its texture here is 4x as large, made with a Catmull-Rom filter (sharp
   edges, no blocks), with the colours a little stronger so the players' dots stand out from the land.
   Made again at most 8 times a second (the minimap changes slowly). */
static int mm_dots(void)                                  /* [Renderer] MinimapDots=0: the dots smoothed like the rest */
{
    static int v = -1;
    if (v < 0) {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        v = GetPrivateProfileIntA("Renderer", "MinimapDots", 1, ini) != 0;
    }
    return v;
}
static int minimap_upload(Surf *r)
{
    enum { D = 512 };
    const int S = r->w, K = D / r->w;                     /* the map 128 (x4), the explored-area mask 64 (x8) */
    if (r->w != r->h || (S != 128 && S != 64)) return 0;
    double now = ee_now();
    if (r->tex && r->tex_w == D && now - r->mm_t < 125.0) return 1;   /* still dirty: made next time */
    if (!r->mem) return 0;
    static float src[128 * 128][4];
    static float tmp[128 * D][4];
    static DWORD out[D * D];
    DWORD row[128];
    static DWORD dot[64 * 64];                             /* 3.9.7: the players' dots of the 64 x 64 layer */
    int ndot = 0;
    for (int y = 0; y < S; y++) {
        convert_row_to_bgra(r->fmt, r->mem + (size_t)y * r->pitch, row, S, r);
        for (int x = 0; x < S; x++) {
            DWORD c = row[x];
            if (S == 64) {                                 /* a player's dot: opaque, a strong colour (or white); the forest
                                                              and food dots stay soft like the land */
                int a = c >> 24, cr = (int)(c >> 16 & 255), cg = (int)(c >> 8 & 255), cb = (int)(c & 255);
                int mx = cr > cg ? (cr > cb ? cr : cb) : (cg > cb ? cg : cb), mn = cr < cg ? (cr < cb ? cr : cb) : (cg < cb ? cg : cb);
                dot[y * 64 + x] = a >= 250 && (mx - mn >= 140 || mn >= 230) ? (c | 0xff000000u) : 0;
                if (dot[y * 64 + x]) { ndot++; c = 0x00000000u; }   /* the fog itself is smoothed without it */
            }
            float b = (float)(c & 255), g = (float)(c >> 8 & 255), rr = (float)(c >> 16 & 255), a = (float)(c >> 24);
            float l = 0.299f * rr + 0.587f * g + 0.114f * b;                      /* +30% colour, a touch brighter */
            float *o = src[y * S + x];
            o[0] = (l + (b - l) * 1.3f) * 1.06f; o[1] = (l + (g - l) * 1.3f) * 1.06f; o[2] = (l + (rr - l) * 1.3f) * 1.06f; o[3] = a;
        }
    }
    {   /* [Debug] MinimapDump=1: the game's own picture, every 10 s, to ee2k_minimap_<size>.raw (BGRA) */
        static int dump = -1; static double last;
        if (dump < 0) { char ini[MAX_PATH]; snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir); dump = GetPrivateProfileIntA("Debug", "MinimapDump", 0, ini); }
        if (dump && now - last > 10000.0) {
            char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\ee2k_minimap_%d.raw", g_dir, S);
            FILE *f = fopen(p, "wb");
            if (f) { for (int y = 0; y < S; y++) { convert_row_to_bgra(r->fmt, r->mem + (size_t)y * r->pitch, row, S, r); fwrite(row, 4, S, f); } fclose(f); }
            last = now;
        }
    }
    static float wt[2][8][4];
    float (*w)[4] = wt[K == 8];
    static int wok[2];
    if (!wok[K == 8]) {                                    /* Catmull-Rom weights for the K output phases */
        for (int p = 0; p < K; p++) {
            float t = (p + 0.5f) / K - 0.5f;               /* offset from the source texel (−0.375 .. 0.375) */
            if (t < 0) t += 1.0f;                          /* taps at -1, 0, 1, 2 around floor */
            float t2 = t * t, t3 = t2 * t;
            w[p][0] = -0.5f * t3 + t2 - 0.5f * t;
            w[p][1] = 1.5f * t3 - 2.5f * t2 + 1.0f;
            w[p][2] = -1.5f * t3 + 2.0f * t2 + 0.5f * t;
            w[p][3] = 0.5f * t3 - 0.5f * t2;
        }
        wok[K == 8] = 1;
    }
    for (int y = 0; y < S; y++)                            /* across */
        for (int ox = 0; ox < D; ox++) {
            int p = ox % K, x0 = ox / K - (((float)(p + 0.5f) / K - 0.5f) < 0 ? 1 : 0);
            float acc[4] = { 0, 0, 0, 0 };
            for (int k = 0; k < 4; k++) {
                int sx = x0 - 1 + k;
                sx = sx < 0 ? 0 : sx >= S ? S - 1 : sx;
                for (int c = 0; c < 4; c++) acc[c] += w[p][k] * src[y * S + sx][c];
            }
            memcpy(tmp[y * D + ox], acc, sizeof acc);
        }
    for (int oy = 0; oy < D; oy++) {                       /* down */
        int p = oy % K, y0 = oy / K - (((float)(p + 0.5f) / K - 0.5f) < 0 ? 1 : 0);
        for (int x = 0; x < D; x++) {
            float acc[4] = { 0, 0, 0, 0 };
            for (int k = 0; k < 4; k++) {
                int sy = y0 - 1 + k;
                sy = sy < 0 ? 0 : sy >= S ? S - 1 : sy;
                for (int c = 0; c < 4; c++) acc[c] += w[p][k] * tmp[sy * D + x][c];
            }
            int v[4];
            for (int c = 0; c < 4; c++) v[c] = acc[c] < 0 ? 0 : acc[c] > 255 ? 255 : (int)(acc[c] + 0.5f);
            out[oy * D + x] = (DWORD)v[3] << 24 | (DWORD)v[2] << 16 | (DWORD)v[1] << 8 | (DWORD)v[0];
        }
    }
    if (S == 64 && ndot && mm_dots()) {                    /* 3.9.7: dots drawn sharp, a little larger, with a dark edge */
        const int G = 1, E = 2;                            /* grow and edge, in texels of the 512 picture (8 per dot) */
        for (int pass = 0; pass < 2; pass++)
            for (int ty = 0; ty < 64; ty++)
                for (int tx = 0; tx < 64; tx++) {
                    DWORD c = dot[ty * 64 + tx];
                    if (!c) continue;
                    int m = pass ? G : G + E;
                    int x0 = tx * K - m, y0 = ty * K - m, x1 = tx * K + K + m, y1 = ty * K + K + m;
                    if (x0 < 0) x0 = 0;
                    if (y0 < 0) y0 = 0;
                    if (x1 > D) x1 = D;
                    if (y1 > D) y1 = D;
                    DWORD v = pass ? c : 0xe0000000u | (c >> 2 & 0x003f3f3fu);   /* the edge: the dot's colour, very dark */
                    for (int y = y0; y < y1; y++)
                        for (int x = x0; x < x1; x++) out[y * D + x] = v;
                }
    }
    if (!r->tex || r->tex_w != D) {
        SAFE_RELEASE(r->srv);
        SAFE_RELEASE(r->tex);
        D3D11_TEXTURE2D_DESC td = { D, D, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &r->tex))) { r->minimap = 0; return 0; }
        ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)r->tex, NULL, &r->srv);
        r->tex_w = D; r->tex_h = D; r->tex_levels = 1;
    }
    ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)r->tex, 0, NULL, out, D * 4, 0);
    r->dirty = 0;
    r->mm_t = now;
    return 1;
}

/* upload changed mip levels of a texture (level 0 owns the D3D11 texture) */
/* 3.9: sharper buttons. EE2K\hd\<key>.rvt holds a 4x picture of one of the game's small textures
   (tools/gen_hdicons.py): the buildings' portraits and the command buttons, which the HD pack cannot
   enlarge because the interface addresses them by texel. The game keeps its own texture size (its
   coordinates are fractions of it); only the Direct3D 11 texture behind it is the bigger picture.
   key: FNV-1a over the size and the top 4 bits of each colour. [Renderer] SharpButtons=0 turns it off. */
static unsigned *s_hd_keys;
static int s_hd_n = -1;
static int hd_cmp(const void *a, const void *b) { unsigned x = *(const unsigned *)a, y = *(const unsigned *)b; return x < y ? -1 : x > y; }
static void hd_load_index(void)
{
    s_hd_n = 0;
    char ini[MAX_PATH], pat[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Renderer", "SharpButtons", 1, ini)) return;
    snprintf(pat, sizeof pat, "%s\\EE2K\\hd\\*.rvt", g_dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    int cap = 0;
    do {
        unsigned k;
        if (sscanf(fd.cFileName, "%8x.rvt", &k) != 1) continue;
        if (s_hd_n == cap) { cap = cap ? cap * 2 : 64; unsigned *n = realloc(s_hd_keys, cap * sizeof *n); if (!n) break; s_hd_keys = n; }
        s_hd_keys[s_hd_n++] = k;
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    qsort(s_hd_keys, s_hd_n, sizeof *s_hd_keys, hd_cmp);
    ee_log("sharp buttons: %d pictures", s_hd_n);
}
static unsigned hd_key(const DWORD *px, int w, int h)
{
    unsigned v = 2166136261u;
#define HMIX(x) v = (v ^ (unsigned)(x)) * 16777619u
    HMIX(w); HMIX(h);
    for (int i = 0; i < w * h; i++) { DWORD c = px[i]; HMIX(c >> 20 & 15); HMIX(c >> 12 & 15); HMIX(c >> 4 & 15); }
#undef HMIX
    return v;
}
/* 1: r's texture is now the sharper picture */
static int hd_swap(Surf *r, const DWORD *px)
{
    if (s_hd_n < 0) hd_load_index();
    if (s_hd_n <= 0 || r->w > 128 || r->h > 128 || r->w < 16 || r->h < 16) return 0;
    unsigned k = hd_key(px, r->w, r->h);
    if (!bsearch(&k, s_hd_keys, s_hd_n, sizeof k, hd_cmp)) return 0;
    char p[MAX_PATH];
    snprintf(p, sizeof p, "%s\\EE2K\\hd\\%08x.rvt", g_dir, k);
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    unsigned hdr[3] = { 0, 0, 0 };
    DWORD *big = NULL;
    int ok = fread(hdr, 4, 3, f) == 3 && hdr[0] == 0x31545652u && hdr[1] >= (unsigned)r->w && hdr[2] >= (unsigned)r->h &&
             hdr[1] <= 1024 && hdr[2] <= 1024 && (big = malloc((size_t)hdr[1] * hdr[2] * 4)) &&
             fread(big, 4, (size_t)hdr[1] * hdr[2], f) == (size_t)hdr[1] * hdr[2];
    fclose(f);
    ID3D11Texture2D *t = NULL;
    ID3D11ShaderResourceView *v = NULL;
    if (ok) {
        D3D11_TEXTURE2D_DESC td = { hdr[1], hdr[2], 0, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET, 0, D3D11_RESOURCE_MISC_GENERATE_MIPS };
        ok = SUCCEEDED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &t)) &&
             SUCCEEDED(ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)t, NULL, &v));
    }
    if (ok) {
        ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)t, 0, NULL, big, hdr[1] * 4, 0);
        ID3D11DeviceContext_GenerateMips(G.ctx, v);
        SAFE_RELEASE(r->srv); SAFE_RELEASE(r->tex);
        r->tex = t; r->srv = v;
        r->tex_w = r->w; r->tex_h = r->h; r->tex_levels = r->levels;   /* as the game's: no new texture next time */
        r->hd = 1;
        static int said;
        if (said++ < 40) ee_log("sharp buttons: %08x %dx%d shown at %ux%u", k, r->w, r->h, hdr[1], hdr[2]);
    } else { SAFE_RELEASE(v); SAFE_RELEASE(t); }
    free(big);
    return ok;
}

void surf_upload(Surf *s)
{
    if (!s || s->kind != SK_TEX) return;
    Surf *r = s->root;
    int any = 0;
    for (Surf *l = r; l; l = l->next) any |= l->dirty;
    if (!any && r->tex) return;
    if (r->minimap && minimap_upload(r)) return;          /* 3.9 */
    if (r->hd) { r->hd = 0; SAFE_RELEASE(r->srv); SAFE_RELEASE(r->tex); }   /* 3.9: the game changed it: its own again */
    TM_BEGIN;
    if (!r->tex || r->tex_w != r->w || r->tex_h != r->h || r->tex_levels != r->levels) {
        SAFE_RELEASE(r->srv);
        SAFE_RELEASE(r->tex);
        D3D11_TEXTURE2D_DESC td = { (UINT)r->w, (UINT)r->h, (UINT)r->levels, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 },
                                    D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &r->tex))) { ee_log("texture %dx%d failed", r->w, r->h); return; }
        ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)r->tex, NULL, &r->srv);
        r->tex_w = r->w; r->tex_h = r->h; r->tex_levels = r->levels;
        for (Surf *l = r; l; l = l->next) l->dirty = 1;
    }
    DWORD *row = NULL;
    size_t cap = 0;
    for (Surf *l = r; l; l = l->next) {
        if (!l->dirty || !l->mem) continue;
        size_t need = (size_t)l->w * l->h * 4;
        if (need > cap) { free(row); row = malloc(need); cap = need; }
        if (!row) break;
        for (int y = 0; y < l->h; y++)
            convert_row_to_bgra(l->fmt, l->mem + (size_t)y * l->pitch, row + (size_t)y * l->w, l->w, r);
        if (l == r) {
            /* stage 3: a small texture whose visible texels are all black and partly transparent is
               one of the game's round blob shadows */
            r->blob = 0;
            if (r->w <= 64 && r->h <= 64) {
                int dark = 1, soft = 0, seen = 0;
                for (int i = 0; i < r->w * r->h && dark; i++) {
                    DWORD c = row[i], a = c >> 24;
                    if (a <= 8) continue;
                    seen = 1;
                    if (((c >> 16) & 255) > 24 || ((c >> 8) & 255) > 24 || (c & 255) > 24) dark = 0;
                    if (a < 240) soft = 1;
                }
                r->blob = dark && soft && seen;
                if (r->blob && cfg.debug) ee_log("blob shadow texture %dx%d (%p)", r->w, r->h, (void *)r);
            }
            {   /* stage 6: the average colour of the visible texels (the climate of the map) */
                double sr = 0, sg = 0, sb = 0, n = 0;
                int step = r->w * r->h > 4096 ? 3 : 1;
                for (int i = 0; i < r->w * r->h; i += step) {
                    DWORD c = row[i];
                    if ((c >> 24) < 128) continue;
                    sr += (c >> 16) & 255; sg += (c >> 8) & 255; sb += c & 255; n++;
                }
                r->avg_ok = n > 0;
                if (n > 0) { r->avg[0] = (float)(sr / n / 255); r->avg[1] = (float)(sg / n / 255); r->avg[2] = (float)(sb / n / 255); }
            }
        }
        if (l == r && hd_swap(r, row)) {                  /* 3.9: a sharper picture instead */
            for (Surf *m = r; m; m = m->next) m->dirty = 0;
            break;
        }
        ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)r->tex, (UINT)l->level, NULL, row, (UINT)l->w * 4, 0);
        l->dirty = 0;
    }
    free(row);
    TM_END(1);
}

/* copy the game's back buffer into system memory (for Lock / GetDC on it) */
/* copy (part of) the game's back buffer into system memory, for Lock / Blt from it */
static void readback_tex(ID3D11Texture2D *src, Surf *s, const RECT *want);
void surf_readback_rect(Surf *s, const RECT *want) { readback_tex(G.rt, s, want); }
static void readback_tex(ID3D11Texture2D *src, Surf *s, const RECT *want)
{
    if (!src || !surf_alloc(s)) return;
    RECT a = { 0, 0, s->w < G.rt_w ? s->w : G.rt_w, s->h < G.rt_h ? s->h : G.rt_h };
    if (want) IntersectRect(&a, &a, want);
    if (a.right <= a.left || a.bottom <= a.top) return;
    if (!G.staging) {
        D3D11_TEXTURE2D_DESC td = { (UINT)G.rt_w, (UINT)G.rt_h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 },
                                    D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ | D3D11_CPU_ACCESS_WRITE, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &G.staging))) return;
    }
    D3D11_BOX box = { (UINT)a.left, (UINT)a.top, 0, (UINT)a.right, (UINT)a.bottom, 1 };
    ID3D11DeviceContext_CopySubresourceRegion(G.ctx, (ID3D11Resource *)G.staging, 0, (UINT)a.left, (UINT)a.top, 0,
                                              (ID3D11Resource *)src, 0, &box);
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ID3D11DeviceContext_Map(G.ctx, (ID3D11Resource *)G.staging, 0, D3D11_MAP_READ, 0, &m))) return;
    int bpp = s->bpp / 8;
    for (int y = a.top; y < a.bottom; y++)
        convert_row_from_bgra(s->fmt, (const DWORD *)((BYTE *)m.pData + (size_t)y * m.RowPitch) + a.left,
                              s->mem + (size_t)y * s->pitch + (size_t)a.left * bpp, a.right - a.left);
    ID3D11DeviceContext_Unmap(G.ctx, (ID3D11Resource *)G.staging, 0);
}

void surf_readback(Surf *s)
{
    surf_readback_rect(s, NULL);
}

static void back_writeback(Surf *s, const RECT *r)
{
    if (!G.rt || !s->mem) return;
    RECT a = { 0, 0, s->w < G.rt_w ? s->w : G.rt_w, s->h < G.rt_h ? s->h : G.rt_h };
    if (r) IntersectRect(&a, &a, r);
    int w = a.right - a.left, h = a.bottom - a.top;
    if (w <= 0 || h <= 0) return;
    DWORD *buf = malloc((size_t)w * h * 4);
    if (!buf) return;
    for (int y = 0; y < h; y++)
        convert_row_to_bgra(s->fmt, s->mem + (size_t)(a.top + y) * s->pitch + (size_t)a.left * (s->bpp / 8), buf + (size_t)y * w, w, NULL);
    D3D11_BOX box = { (UINT)a.left, (UINT)a.top, 0, (UINT)a.right, (UINT)a.bottom, 1 };
    ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)G.rt, 0, &box, buf, (UINT)w * 4, 0);
    free(buf);
}

static void fill_desc(Surf *s, DDSURFACEDESC2 *d)
{
    DDSURFACEDESC2 t;
    memset(&t, 0, sizeof t);
    t.dwSize = sizeof t;
    t.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT;
    t.dwWidth = (DWORD)s->w;
    t.dwHeight = (DWORD)s->h;
    t.lPitch = s->pitch;
    pf_from_fmt(s->fmt, &t.ddpfPixelFormat);
    t.ddsCaps.dwCaps = s->caps;
    t.ddsCaps.dwCaps2 = s->caps2;
    if (s->kind == SK_TEX && s->root->levels > 1) {
        t.dwFlags |= DDSD_MIPMAPCOUNT;
        t.dwMipMapCount = (DWORD)(s->root->levels - s->level);
    }
    if (s->kind == SK_PRIMARY) {
        t.dwFlags |= DDSD_BACKBUFFERCOUNT;
        t.dwBackBufferCount = s->next ? 1 : 0;
    }
    if (s->kind == SK_ZBUF) t.dwFlags &= ~DDSD_PITCH;
    if (s->has_ckey) {
        t.dwFlags |= DDSD_CKSRCBLT;
        t.ddckCKSrcBlt.dwColorSpaceLowValue = s->ckey_lo;
        t.ddckCKSrcBlt.dwColorSpaceHighValue = s->ckey_hi;
    }
    DWORD size = d->dwSize;
    if (size != sizeof(DDSURFACEDESC) && size != sizeof(DDSURFACEDESC2)) size = sizeof(DDSURFACEDESC2);
    memcpy(d, &t, size);
    d->dwSize = size;
}

/* ---- IUnknown */
static HRESULT WINAPI s_QueryInterface(IDirectDrawSurface7 *This, REFIID iid, void **out)
{
    Surf *s = surf_from(This);
    TRACE("Surface::QueryInterface");
    if (!out) return E_POINTER;
    if (IsEqualGUID(iid, &IID_IUnknown) || IsEqualGUID(iid, &IID_IDirectDrawSurface7) ||
        IsEqualGUID(iid, &IID_IDirectDrawSurface4) || IsEqualGUID(iid, &IID_IDirectDrawSurface3) ||
        IsEqualGUID(iid, &IID_IDirectDrawSurface2) || IsEqualGUID(iid, &IID_IDirectDrawSurface)) {
        *out = This;
        IDirectDrawSurface7_AddRef(This);
        return S_OK;
    }
    if (IsEqualGUID(iid, &IID_IDirectDrawGammaControl)) {
        *out = &s->gammaVtbl;
        IDirectDrawSurface7_AddRef(This);
        return S_OK;
    }
    *out = NULL;
    ee_log("Surface::QueryInterface: unsupported interface %08lx", iid->Data1);
    return E_NOINTERFACE;
}

static ULONG WINAPI s_AddRef(IDirectDrawSurface7 *This)
{
    return (ULONG)InterlockedIncrement(&surf_from(This)->root->ref);
}

static ULONG WINAPI s_Release(IDirectDrawSurface7 *This)
{
    Surf *r = surf_from(This)->root;
    LONG n = InterlockedDecrement(&r->ref);
    if (n == 0) {
        LOCK();
        if (r->dd && r->dd->primary == r) r->dd->primary = NULL;
        surf_free_chain(r);
        UNLOCK();
    }
    return (ULONG)(n < 0 ? 0 : n);
}

/* ---- attachments */
static HRESULT WINAPI s_AddAttachedSurface(IDirectDrawSurface7 *This, IDirectDrawSurface7 *att)
{
    Surf *s = surf_from(This), *a = surf_from(att);
    TRACE("Surface::AddAttachedSurface");
    if (!a) return DDERR_INVALIDPARAMS;
    if (a->kind == SK_ZBUF) {
        if (s->kind == SK_PRIMARY && s->next) s = s->next;
        if (s->zbuf) IDirectDrawSurface7_Release((IDirectDrawSurface7 *)s->zbuf);
        s->zbuf = a;
        IDirectDrawSurface7_AddRef(att);
        return DD_OK;
    }
    UNIMPL("AddAttachedSurface (non z-buffer)");
    return DDERR_CANNOTATTACHSURFACE;
}

static HRESULT WINAPI s_DeleteAttachedSurface(IDirectDrawSurface7 *This, DWORD flags, IDirectDrawSurface7 *att)
{
    Surf *s = surf_from(This), *a = surf_from(att);
    (void)flags;
    if (s->kind == SK_PRIMARY && s->next) s = s->next;
    if (s->zbuf && (!a || a == s->zbuf)) {
        Surf *z = s->zbuf;
        s->zbuf = NULL;
        IDirectDrawSurface7_Release((IDirectDrawSurface7 *)z);
        return DD_OK;
    }
    return DDERR_SURFACENOTATTACHED;
}

static HRESULT WINAPI s_GetAttachedSurface(IDirectDrawSurface7 *This, LPDDSCAPS2 caps, IDirectDrawSurface7 **out)
{
    Surf *s = surf_from(This), *f = NULL;
    TRACE("Surface::GetAttachedSurface");
    if (!caps || !out) return DDERR_INVALIDPARAMS;
    DWORD c = caps->dwCaps;
    if (c & DDSCAPS_ZBUFFER) f = (s->kind == SK_PRIMARY && s->next) ? s->next->zbuf : s->zbuf;
    else if (c & (DDSCAPS_BACKBUFFER | DDSCAPS_FLIP)) f = s->kind == SK_PRIMARY ? s->next : (s->kind == SK_BACK ? s->root : NULL);
    else if (c & DDSCAPS_MIPMAP) f = s->next;
    else if (c & DDSCAPS_TEXTURE) f = s->next;
    if (!f) { *out = NULL; return DDERR_NOTFOUND; }
    *out = (IDirectDrawSurface7 *)f;
    IDirectDrawSurface7_AddRef(*out);
    return DD_OK;
}

static HRESULT WINAPI s_EnumAttachedSurfaces(IDirectDrawSurface7 *This, LPVOID ctx, LPDDENUMSURFACESCALLBACK7 cb)
{
    Surf *s = surf_from(This);
    Surf *list[2] = { s->kind == SK_PRIMARY || s->kind == SK_TEX ? s->next : NULL, s->zbuf };
    for (int i = 0; i < 2; i++) {
        if (!list[i]) continue;
        DDSURFACEDESC2 d;
        d.dwSize = sizeof d;
        fill_desc(list[i], &d);
        IDirectDrawSurface7_AddRef((IDirectDrawSurface7 *)list[i]);
        if (cb((IDirectDrawSurface7 *)list[i], &d, ctx) == DDENUMRET_CANCEL) break;
    }
    return DD_OK;
}

/* ---- blits */
static void cpu_fill(Surf *s, const RECT *r, DWORD color)
{
    if (!surf_alloc(s)) return;
    RECT a = { 0, 0, s->w, s->h };
    if (r) IntersectRect(&a, &a, r);
    int bpp = s->bpp / 8;
    for (int y = a.top; y < a.bottom; y++) {
        BYTE *p = s->mem + (size_t)y * s->pitch + (size_t)a.left * bpp;
        for (int x = a.left; x < a.right; x++, p += bpp) {
            if (bpp == 4) *(DWORD *)p = color;
            else if (bpp == 2) *(WORD *)p = (WORD)color;
            else if (bpp == 3) { p[0] = (BYTE)color; p[1] = (BYTE)(color >> 8); p[2] = (BYTE)(color >> 16); }
            else *p = (BYTE)color;
        }
    }
    s->dirty = 1;
}

static void cpu_blit(Surf *d, const RECT *dr, Surf *s, const RECT *sr, int use_key)
{
    if (!surf_alloc(d) || !s->mem) return;
    RECT D = dr ? *dr : (RECT){ 0, 0, d->w, d->h };
    RECT S = sr ? *sr : (RECT){ 0, 0, s->w, s->h };
    int dw = D.right - D.left, dh = D.bottom - D.top, sw = S.right - S.left, sh = S.bottom - S.top;
    if (dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0) return;
    DWORD *srow = malloc((size_t)sw * 4), *drow = malloc((size_t)dw * 4);
    if (!srow || !drow) { free(srow); free(drow); return; }
    for (int y = 0; y < dh; y++) {
        int dy = D.top + y, sy = S.top + (int)((long long)y * sh / dh);
        if (dy < 0 || dy >= d->h || sy < 0 || sy >= s->h) continue;
        convert_row_to_bgra(s->fmt, s->mem + (size_t)sy * s->pitch + (size_t)S.left * (s->bpp / 8), srow, sw, use_key ? s : NULL);
        BYTE *dp = d->mem + (size_t)dy * d->pitch;
        DWORD *cur = drow;
        int bppd = d->bpp / 8;
        convert_row_to_bgra(d->fmt, dp + (size_t)(D.left > 0 ? D.left : 0) * bppd, cur, dw, NULL);
        for (int x = 0; x < dw; x++) {
            DWORD c = srow[(long long)x * sw / dw];
            if (use_key && c == 0) continue;
            cur[x] = c;
        }
        if (D.left >= 0 && D.left + dw <= d->w)
            convert_row_from_bgra(d->fmt, cur, dp + (size_t)D.left * bppd, dw);
    }
    free(srow); free(drow);
    d->dirty = 1;
}

/* a plain surface whose newest pixels are on the GPU (copied there from the back buffer):
   bring them back to system memory before the CPU looks at them */
int trace_blits_now(void)
{
    return cfg.trace_blits && G.frames >= (DWORD)cfg.trace_blits && G.frames < (DWORD)cfg.trace_blits + 12;
}
/* debug: a file "ee2k_trace_now" next to the exe starts a 12-frame surface trace */
static void trace_trigger(void)
{
    static DWORD last;
    /* Ctrl+Shift+F12 in game: log the next 12 frames and save the first two as pictures
       (for bug reports: ee2k_renderer.log and dump_tb_*.bmp next to the game) */
    if ((GetAsyncKeyState(VK_F12) & 0x8000) && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_SHIFT) & 0x8000) &&
        G.frames - last > 60) {
        last = G.frames;
        cfg.trace_blits = (int)G.frames + 1;
        ee_log("trace from frame %lu (Ctrl+Shift+F12)", G.frames + 1);
        return;
    }
    static DWORD last_file;                  /* (its own counter: it must not hold back the keys) */
    if (!cfg.debug || G.frames - last_file < 4) return;
    last_file = G.frames;
    char p[MAX_PATH];
    snprintf(p, sizeof p, "%s\\ee2k_trace_now", g_dir);
    if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) { DeleteFileA(p); cfg.trace_blits = (int)G.frames + 1; ee_log("trace from frame %lu", G.frames + 1); }
}
#define TB(...) do { if (trace_blits_now()) ee_log(__VA_ARGS__); } while (0)

static void plain_pull(Surf *s)
{
    if (!s->gpu_newer || !s->tex) { s->gpu_newer = 0; return; }
    s->gpu_newer = 0;
    D3D11_TEXTURE2D_DESC td = { (UINT)s->w, (UINT)s->h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_STAGING, 0,
                                D3D11_CPU_ACCESS_READ, 0 };
    ID3D11Texture2D *st = NULL;
    if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &st))) return;
    ID3D11DeviceContext_CopyResource(G.ctx, (ID3D11Resource *)st, (ID3D11Resource *)s->tex);
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(ID3D11DeviceContext_Map(G.ctx, (ID3D11Resource *)st, 0, D3D11_MAP_READ, 0, &m))) {
        for (int y = 0; y < s->h; y++)
            convert_row_from_bgra(s->fmt, (const DWORD *)((BYTE *)m.pData + (size_t)y * m.RowPitch), s->mem + (size_t)y * s->pitch, s->w);
        ID3D11DeviceContext_Unmap(G.ctx, (ID3D11Resource *)st, 0);
    }
    ID3D11Texture2D_Release(st);
    s->dirty = 0;
    s->keyed = 0;
}

/* a plain (off-screen) surface as a GPU texture, re-uploaded when its pixels change */
static ID3D11ShaderResourceView *plain_srv(Surf *s, int keyed)
{
    if (!s->mem) return NULL;
    if (s->tex && (s->tex_w != s->w || s->tex_h != s->h)) { SAFE_RELEASE(s->srv); SAFE_RELEASE(s->tex); }
    if (!s->tex) {
        D3D11_TEXTURE2D_DESC td = { (UINT)s->w, (UINT)s->h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &s->tex))) return NULL;
        ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)s->tex, NULL, &s->srv);
        s->tex_w = s->w; s->tex_h = s->h;
        s->dirty = 1;
    }
    if (s->gpu_newer && !keyed) return s->srv;      /* contents were copied on the GPU */
    if (s->gpu_newer) plain_pull(s);
    if (s->dirty || s->keyed != keyed) {
        DWORD *buf = malloc((size_t)s->w * s->h * 4);
        if (!buf) return NULL;
        for (int y = 0; y < s->h; y++)
            convert_row_to_bgra(s->fmt, s->mem + (size_t)y * s->pitch, buf + (size_t)y * s->w, s->w, keyed ? s : NULL);
        ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)s->tex, 0, NULL, buf, (UINT)s->w * 4, 0);
        free(buf);
        s->dirty = 0;
        s->keyed = keyed;
    }
    return s->srv;
}

/* blit from a system-memory surface onto the game's render target, scaled on the GPU
   (the mouse cursor and video frames come this way; the cursor uses a source colour key) */
static void gpu_blit_to_rt(ID3D11RenderTargetView *rtv, const RECT *dr, Surf *s, const RECT *sr, int keyed, ID3D11ShaderResourceView *own)
{
    RECT S = sr ? *sr : (RECT){ 0, 0, s->w, s->h };
    RECT D = dr ? *dr : (RECT){ 0, 0, G.rt_w, G.rt_h };
    if (S.right <= S.left || S.bottom <= S.top) return;
    ID3D11ShaderResourceView *v = own;       /* the front or back buffer itself (not the target) */
    int sw = s->w, sh = s->h;
    if (v) { sw = G.rt_w; sh = G.rt_h; keyed = 0; }
    else if (s->kind == SK_TEX) { surf_upload(s); v = s->root->srv; }
    else v = plain_srv(s, keyed && s->has_ckey);
    if (!v) return;
    int linear = (D.right - D.left) != (S.right - S.left) || (D.bottom - D.top) != (S.bottom - S.top);
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &rtv, NULL);
    quad_draw(v, &D, &S, sw, sh, (linear ? 1 : 0) | (keyed ? 4 : 0), G.rt_w, G.rt_h, NULL);
    device_invalidate_rt();
}

static DWORD fill_to_bgra(Surf *d, DWORD c)
{
    DWORD out = 0;
    BYTE raw[4] = { (BYTE)c, (BYTE)(c >> 8), (BYTE)(c >> 16), (BYTE)(c >> 24) };
    convert_row_to_bgra(d->fmt, raw, &out, 1, NULL);
    return out;
}

static HRESULT WINAPI s_Blt(IDirectDrawSurface7 *This, LPRECT dr, IDirectDrawSurface7 *src, LPRECT sr, DWORD flags, LPDDBLTFX fx)
{
    Surf *d = surf_from(This), *s = surf_from(src);
    TRACE("Surface::Blt");
    TB("[%lu] f%lu Blt %p(k%d %dx%d) <- %p(k%d %dx%d) src %ld,%ld-%ld,%ld dst %ld,%ld-%ld,%ld flags %08lx", GetCurrentThreadId(), G.frames,
       (void *)d, d->kind, d->w, d->h, (void *)s, s ? s->kind : 0, s ? s->w : 0, s ? s->h : 0, sr ? sr->left : -1, sr ? sr->top : -1,
       sr ? sr->right : -1, sr ? sr->bottom : -1, dr ? dr->left : -1, dr ? dr->top : -1, dr ? dr->right : -1, dr ? dr->bottom : -1, flags);
    if (dump_frame_active()) ee_log("Blt dst kind %d src kind %d %dx%d flags %lx rect %ld,%ld-%ld,%ld", d->kind, s ? s->kind : 0, s ? s->w : 0, s ? s->h : 0,
                                    flags, dr ? dr->left : 0, dr ? dr->top : 0, dr ? dr->right : 0, dr ? dr->bottom : 0);
    LOCK();
    if (d->kind == SK_PRIMARY && s && (s->kind == SK_BACK || s == d->next)) {     /* windowed present */
        backend_present(0);
        UNLOCK();
        return DD_OK;
    }
    /* stage 3: 2D work on the back buffer ends the 3D part of the frame (the cursor thread only
       touches the front buffer, so it never ends a frame early) */
    if (d->kind == SK_BACK || (s && s->kind == SK_BACK)) shadow_flush();
    int to_front = d->kind == SK_PRIMARY && d->next && G.fr_rtv;
    if (d->kind == SK_PRIMARY && d->next && !to_front) d = d->next;
    int to_rt = d->kind == SK_BACK || to_front;
    ID3D11RenderTargetView *trtv = to_front ? G.fr_rtv : G.rtv;
    int src_front = s && s->kind == SK_PRIMARY && s->next && G.fr;
    if (flags & DDBLT_COLORFILL) {
        DWORD c = fx ? fx->dwFillColor : 0;
        if (to_rt) {
            DWORD bgra = fill_to_bgra(d, c);
            float col[4] = { ((bgra >> 16) & 255) / 255.f, ((bgra >> 8) & 255) / 255.f, (bgra & 255) / 255.f, 1.f };
            RECT D = dr ? *dr : (RECT){ 0, 0, G.rt_w, G.rt_h };
            if (!dr || (D.left <= 0 && D.top <= 0 && D.right >= G.rt_w && D.bottom >= G.rt_h)) {
                ID3D11DeviceContext_ClearRenderTargetView(G.ctx, trtv, col);
            } else {
                ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &trtv, NULL);
                quad_draw(NULL, &D, NULL, 1, 1, 0, G.rt_w, G.rt_h, col);
                device_invalidate_rt();
            }
        } else if (d->kind != SK_ZBUF) {
            cpu_fill(d, dr, c);
        }
        UNLOCK();
        return DD_OK;
    }
    if (flags & DDBLT_DEPTHFILL) {
        shadow_flush();
        if (G.dsv) ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
        if (G.ms_dsv) ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.ms_dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
        shadow_lz_clear(NULL);
        UNLOCK();
        return DD_OK;
    }
    if (!s) { UNLOCK(); return DDERR_INVALIDPARAMS; }
    {
        static LONG nlog;
        if (cfg.debug >= 2 && InterlockedIncrement(&nlog) <= 40)
            ee_log("Blt %dx%d kind %d -> %dx%d kind %d, src %ld,%ld-%ld,%ld dst %ld,%ld-%ld,%ld flags %08lx",
                   s->w, s->h, s->kind, d->w, d->h, d->kind, sr ? sr->left : -1, sr ? sr->top : -1, sr ? sr->right : -1,
                   sr ? sr->bottom : -1, dr ? dr->left : -1, dr ? dr->top : -1, dr ? dr->right : -1, dr ? dr->bottom : -1, flags);
    }
    TM_BEGIN;
    if ((s->kind == SK_BACK || src_front) && d->kind == SK_PLAIN && !(flags & DDBLT_KEYSRC) && d->mem) {
        RECT S = sr ? *sr : (RECT){ 0, 0, s->w, s->h }, D = dr ? *dr : (RECT){ 0, 0, d->w, d->h };
        if (S.right - S.left == D.right - D.left && S.bottom - S.top == D.bottom - D.top && D.left >= 0 && D.top >= 0 &&
            D.right <= d->w && D.bottom <= d->h && S.left >= 0 && S.top >= 0 && S.right <= G.rt_w && S.bottom <= G.rt_h &&
            plain_srv(d, 0)) {
            D3D11_BOX box = { (UINT)S.left, (UINT)S.top, 0, (UINT)S.right, (UINT)S.bottom, 1 };
            ID3D11DeviceContext_CopySubresourceRegion(G.ctx, (ID3D11Resource *)d->tex, 0, (UINT)D.left, (UINT)D.top, 0,
                                                      (ID3D11Resource *)(src_front ? G.fr : G.rt), 0, &box);
            d->gpu_newer = 1;
            TM_END(6);
            UNLOCK();
            return DD_OK;
        }
    }
    /* the front / back buffer as a source of a blit onto the other one: straight from its texture */
    ID3D11ShaderResourceView *own = NULL;
    if (to_rt && !(flags & DDBLT_KEYSRC)) {
        if (src_front && !to_front) own = G.fr_srv;
        else if (s->kind == SK_BACK && to_front) own = G.rt_srv;
    }
    if (!own) {
        if (s->kind == SK_PLAIN) plain_pull(s);
        if (d->kind == SK_PLAIN) plain_pull(d);
        if (s->kind == SK_BACK) surf_readback_rect(s, sr);
        else if (src_front) readback_tex(G.fr, s, sr);
    }
    if (to_rt) { gpu_blit_to_rt(trtv, dr, s, sr, (flags & DDBLT_KEYSRC) != 0, own); TM_END((flags & DDBLT_KEYSRC) ? 7 : 4); }
    else { cpu_blit(d, dr, s, sr, (flags & DDBLT_KEYSRC) != 0); TM_END(5); }
    if ((flags & DDBLT_KEYSRC) && (to_front || d->kind == SK_BACK) && dr && s->w <= 96 && s->h <= 96) {
        extern int g_cursor_x, g_cursor_y;   /* 3.2: the game's cursor (its sprite's top-left = the tip) */
        g_cursor_x = dr->left; g_cursor_y = dr->top;
    }
    if (to_front && (flags & DDBLT_KEYSRC)) show_front();      /* the cursor thread drew the cursor */
    UNLOCK();
    return DD_OK;
}

static HRESULT WINAPI s_BltFast(IDirectDrawSurface7 *This, DWORD x, DWORD y, IDirectDrawSurface7 *src, LPRECT sr, DWORD flags)
{
    Surf *s = surf_from(src);
    TRACE("Surface::BltFast");
    TB("[%lu] f%lu BltFast %p(k%d) <- %p(k%d %dx%d) at %lu,%lu src %ld,%ld-%ld,%ld flags %08lx", GetCurrentThreadId(), G.frames,
       (void *)surf_from(This), surf_from(This)->kind, (void *)s, s ? s->kind : 0, s ? s->w : 0, s ? s->h : 0, x, y,
       sr ? sr->left : -1, sr ? sr->top : -1, sr ? sr->right : -1, sr ? sr->bottom : -1, flags);
    if (dump_frame_active() && s) ee_log("BltFast dst kind %d src kind %d %dx%d at %lu,%lu", surf_from(This)->kind, s->kind, s->w, s->h, x, y);
    if (!s) return DDERR_INVALIDPARAMS;
    RECT S = sr ? *sr : (RECT){ 0, 0, s->w, s->h };
    RECT D = { (LONG)x, (LONG)y, (LONG)x + S.right - S.left, (LONG)y + S.bottom - S.top };
    return s_Blt(This, &D, src, &S, (flags & DDBLTFAST_SRCCOLORKEY) ? DDBLT_KEYSRC : 0, NULL);
}

static HRESULT WINAPI s_BltBatch(IDirectDrawSurface7 *This, LPDDBLTBATCH b, DWORD n, DWORD f)
{
    (void)This; (void)b; (void)n; (void)f;
    UNIMPL("Surface::BltBatch");
    return DDERR_UNSUPPORTED;
}

/* 2.8.1: frame-rate limit. Waits before the frame is shown, outside the backend lock (the game's
   cursor thread keeps drawing meanwhile): sleeps for most of the wait and spins the last 1.5 ms */
/* 3.8: a high-resolution waitable timer (Windows 10 1803 and later) wakes within a fraction of a millisecond,
   so the wait sleeps for all but the last 0.3 ms instead of 1.5 ms (less spinning, the same steady pace) */
static void frame_limit(void)
{
    if (cfg.fps_limit <= 0) return;
    static LARGE_INTEGER freq, next;
    static int period;
    static HANDLE timer;
    static int timer_tried;
    if (!freq.QuadPart) QueryPerformanceFrequency(&freq);
    if (!period) { period = 1; timeBeginPeriod(1); }
    if (!timer_tried) {
        timer_tried = 1;
        timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        ee_log("frame rate limit %d: %s timer", cfg.fps_limit, timer ? "high-resolution" : "standard");
    }
    LONGLONG step = freq.QuadPart / cfg.fps_limit;
    LONGLONG margin = freq.QuadPart * (timer ? 3 : 15) / 10000;            /* 0.3 ms or 1.5 ms spun at the end */
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!next.QuadPart || now.QuadPart - next.QuadPart > step * 2) next.QuadPart = now.QuadPart;   /* late: no catching up */
    while (now.QuadPart < next.QuadPart) {
        LONGLONG left = next.QuadPart - now.QuadPart;
        if (left > margin) {
            LONGLONG us = (left - margin) * 1000000 / freq.QuadPart;
            if (timer) {
                LARGE_INTEGER due;
                due.QuadPart = -(us * 10);                                    /* relative, 100 ns units */
                if (SetWaitableTimerEx(timer, &due, 0, NULL, NULL, NULL, 0)) WaitForSingleObject(timer, INFINITE);
                else Sleep((DWORD)(us / 1000));
            } else Sleep((DWORD)(us / 1000));
        } else YieldProcessor();
        QueryPerformanceCounter(&now);
    }
    next.QuadPart += step;
}

static HRESULT WINAPI s_Flip(IDirectDrawSurface7 *This, IDirectDrawSurface7 *target, DWORD flags)
{
    frame_limit();
    (void)This; (void)target;
    TRACE("Surface::Flip");
    TB("[%lu] f%lu Flip flags %08lx", GetCurrentThreadId(), G.frames, flags);
    LOCK();
    int interval = cfg.vsync >= 0 ? cfg.vsync : ((flags & DDFLIP_NOVSYNC) ? 0 : 1);
    backend_present(interval);
    if (G.fr) {                              /* page flip: the old front buffer becomes the back buffer */
        ID3D11Texture2D *t = G.rt; G.rt = G.fr; G.fr = t;
        ID3D11RenderTargetView *v = G.rtv; G.rtv = G.fr_rtv; G.fr_rtv = v;
        ID3D11ShaderResourceView *r = G.rt_srv; G.rt_srv = G.fr_srv; G.fr_srv = r;
        device_invalidate_rt();
    }
    UNLOCK();
    { extern void mi_apply_pending(void); mi_apply_pending(); }   /* 3.2: a game-speed button */
    { extern void modes_frame(void); modes_frame(); }             /* 3.9.8: Regicide */
    return DD_OK;
}

/* ---- lock / DC */
static HRESULT WINAPI s_Lock(IDirectDrawSurface7 *This, LPRECT r, LPDDSURFACEDESC2 d, DWORD flags, HANDLE ev)
{
    Surf *s = surf_from(This);
    (void)ev;
    if (dump_frame_active()) ee_log("Lock kind %d %dx%d", s->kind, s->w, s->h);
    TB("[%lu] f%lu Lock %p(k%d %dx%d) rect %ld,%ld-%ld,%ld flags %08lx", GetCurrentThreadId(), G.frames, (void *)s, s->kind, s->w, s->h,
       r ? r->left : -1, r ? r->top : -1, r ? r->right : -1, r ? r->bottom : -1, flags);
    TRACE("Surface::Lock");
    if (!d) return DDERR_INVALIDPARAMS;
    LOCK();
    if (s->kind == SK_BACK || s->kind == SK_PRIMARY) shadow_flush();
    Surf *t = (s->kind == SK_PRIMARY && s->next) ? s->next : s;
    if (t->kind == SK_ZBUF) { UNLOCK(); UNIMPL("Lock z-buffer"); return DDERR_UNSUPPORTED; }
    TM_BEGIN;
    if (t->kind == SK_BACK && cfg.debug) ee_log("Lock on the back buffer (flags %08lx)", flags);
    if (t->kind == SK_BACK) {
        if (!(flags & DDLOCK_WRITEONLY)) surf_readback_rect(t, r);
        else surf_alloc(t);
    } else if (!surf_alloc(t)) { UNLOCK(); return DDERR_OUTOFMEMORY; }
    if (t->kind == SK_PLAIN) plain_pull(t);
    fill_desc(t, d);
    BYTE *p = t->mem;
    t->lock_rect_set = r != NULL;
    if (r) { t->lock_rect = *r; p += (size_t)r->top * t->pitch + (size_t)r->left * (t->bpp / 8); }
    d->lpSurface = p;
    d->dwFlags |= DDSD_LPSURFACE;
    t->locked++;
    TM_END(5);
    UNLOCK();
    return DD_OK;
}

static HRESULT WINAPI s_Unlock(IDirectDrawSurface7 *This, LPRECT r)
{
    Surf *s = surf_from(This);
    (void)r;
    TRACE("Surface::Unlock");
    LOCK();
    Surf *t = (s->kind == SK_PRIMARY && s->next) ? s->next : s;
    if (t->locked) t->locked--;
    if (t->kind == SK_BACK) back_writeback(t, t->lock_rect_set ? &t->lock_rect : NULL);
    else { t->dirty = 1; t->gpu_newer = 0; }
    t->uniq++;
    UNLOCK();
    return DD_OK;
}

/* The original renderer draws all UI text with GDI straight onto the back buffer every frame.
   Reading the GPU target back for that would cost a full-screen copy each way, so the DC is a
   DIB cleared to opaque black instead; on ReleaseDC every pixel GDI touched (GDI writes alpha 0,
   or a colour other than the clear value) is uploaded as an overlay and blended onto the target. */
#define OVL_CLEAR 0xff000000u

static int back_getdc(HDC *out)
{
    int w = G.rt_w, h = G.rt_h;
    if (!G.bdib || G.bw != w || G.bh != h) {
        if (G.bdc) { SelectObject(G.bdc, G.bold); DeleteDC(G.bdc); G.bdc = NULL; }
        if (G.bdib) { DeleteObject(G.bdib); G.bdib = NULL; }
        BITMAPINFO bi;
        memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void *bits = NULL;
        G.bdib = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
        if (!G.bdib) return 0;
        G.bbits = bits;
        G.bw = w; G.bh = h;
        for (size_t i = 0; i < (size_t)w * h; i++) G.bbits[i] = OVL_CLEAR;
        SetRectEmpty(&G.bdirty);
        G.bdc = CreateCompatibleDC(NULL);
        G.bold = SelectObject(G.bdc, G.bdib);
    }
    SetBoundsRect(G.bdc, NULL, DCB_RESET | DCB_ENABLE);
    text_session_begin(G.bdc);
    *out = G.bdc;
    return 1;
}

static void back_releasedc_(void);
static void back_releasedc(void)
{
    TM_BEGIN;
    back_releasedc_();                 /* anything GDI drew into the DIB (lines, shapes, ...) */
    text_session_end();                /* then the text, drawn sharp on the GPU */
    TM_END(2);
}
static void back_releasedc_(void)
{
    int w = G.bw, h = G.bh;
    GdiFlush();
    /* GDI's own record of where it drew limits the scan (whole surface if not available) */
    RECT gb;
    UINT st = GetBoundsRect(G.bdc, &gb, DCB_RESET);
    RECT scan = { 0, 0, w, h };
    if (st & DCB_SET) { RECT full = scan; InflateRect(&gb, 2, 2); IntersectRect(&scan, &gb, &full); }
    else if (st == DCB_RESET) return;              /* nothing was drawn */
    int x0 = w, y0 = h, x1 = -1, y1 = -1;
    for (int y = scan.top; y < scan.bottom; y++) {
        const DWORD *row = G.bbits + (size_t)y * w;
        int first = -1, last = -1;
        for (int x = scan.left; x < scan.right; x++) if (row[x] != OVL_CLEAR) { if (first < 0) first = x; last = x; }
        if (first >= 0) {
            if (first < x0) x0 = first;
            if (last > x1) x1 = last;
            if (y < y0) y0 = y;
            y1 = y;
        }
    }
    if (x1 < 0) return;
    int bw = x1 - x0 + 1, bh = y1 - y0 + 1;
    if (trace_blits_now()) {                  /* what GDI drew (not text): its box and main colours */
        DWORD cols[4] = { 0 }; long cnt[4] = { 0 };
        for (int y = y0; y <= y1; y += 2)
            for (int x = x0; x <= x1; x += 2) {
                DWORD c = G.bbits[(size_t)y * w + x];
                if (c == OVL_CLEAR) continue;
                c &= 0xffffff;
                int k = 0;
                while (k < 4 && cnt[k] && cols[k] != c) k++;
                if (k < 4) { cols[k] = c; cnt[k]++; }
            }
        ee_log("[%lu] f%lu gdi box %d,%d-%d,%d colours %06lx x%ld %06lx x%ld %06lx x%ld %06lx x%ld", GetCurrentThreadId(), G.frames,
               x0, y0, x1 + 1, y1 + 1, cols[0], cnt[0], cols[1], cnt[1], cols[2], cnt[2], cols[3], cnt[3]);
    }
    if (!G.ovl || G.ovl_w != w || G.ovl_h != h) {
        SAFE_RELEASE(G.ovl_srv); SAFE_RELEASE(G.ovl);
        D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &G.ovl))) return;
        ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)G.ovl, NULL, &G.ovl_srv);
        G.ovl_w = w; G.ovl_h = h;
    }
    DWORD *buf = malloc((size_t)bw * bh * 4);
    if (!buf) return;
    for (int y = 0; y < bh; y++) {
        DWORD *row = G.bbits + (size_t)(y0 + y) * w + x0, *o = buf + (size_t)y * bw;
        for (int x = 0; x < bw; x++) {
            DWORD c = row[x];
            o[x] = c == OVL_CLEAR ? 0 : (c | 0xff000000u);
            row[x] = OVL_CLEAR;
        }
    }
    D3D11_BOX box = { (UINT)x0, (UINT)y0, 0, (UINT)x1 + 1, (UINT)y1 + 1, 1 };
    ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)G.ovl, 0, &box, buf, (UINT)bw * 4, 0);
    free(buf);
    RECT r = { x0, y0, x1 + 1, y1 + 1 };
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &G.rtv, NULL);
    quad_draw(G.ovl_srv, &r, &r, w, h, 4, G.rt_w, G.rt_h, NULL);
    device_invalidate_rt();
}

static HRESULT WINAPI s_GetDC(IDirectDrawSurface7 *This, HDC *out)
{
    Surf *s = surf_from(This);
    TRACE("Surface::GetDC");
    if (dump_frame_active()) ee_log("GetDC kind %d", s->kind);
    TB("[%lu] f%lu GetDC %p(k%d)", GetCurrentThreadId(), G.frames, (void *)s, s->kind);
    if (!out) return DDERR_INVALIDPARAMS;
    LOCK();
    if (s->kind == SK_BACK || s->kind == SK_PRIMARY) shadow_flush();
    Surf *t = (s->kind == SK_PRIMARY && s->next) ? s->next : s;
    if (t->kind == SK_BACK) {
        int ok = back_getdc(out);
        if (ok) t->dc = G.bdc;
        UNLOCK();
        return ok ? DD_OK : DDERR_GENERIC;
    }
    if (t->dc) { UNLOCK(); return DDERR_DCALREADYCREATED; }
    surf_alloc(t);
    if (t->kind == SK_PLAIN) plain_pull(t);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = t->w;
    bi.bmiHeader.biHeight = -t->h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    t->dib = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &t->dib_bits, NULL, 0);
    if (!t->dib) { UNLOCK(); return DDERR_GENERIC; }
    for (int y = 0; y < t->h; y++)
        convert_row_to_bgra(t->fmt, t->mem + (size_t)y * t->pitch, (DWORD *)t->dib_bits + (size_t)y * t->w, t->w, NULL);
    t->dc = CreateCompatibleDC(NULL);
    t->old_bmp = SelectObject(t->dc, t->dib);
    *out = t->dc;
    UNLOCK();
    return DD_OK;
}

static HRESULT WINAPI s_ReleaseDC(IDirectDrawSurface7 *This, HDC dc)
{
    Surf *s = surf_from(This);
    (void)dc;
    TRACE("Surface::ReleaseDC");
    LOCK();
    Surf *t = (s->kind == SK_PRIMARY && s->next) ? s->next : s;
    if (t->kind == SK_BACK) {
        if (t->dc) back_releasedc();
        t->dc = NULL;
        UNLOCK();
        return DD_OK;
    }
    if (!t->dc) { UNLOCK(); return DDERR_NODC; }
    GdiFlush();
    for (int y = 0; y < t->h; y++) {
        DWORD *row = (DWORD *)t->dib_bits + (size_t)y * t->w;
        if (t->fmt == FMT_A8R8G8B8) {
            /* GDI leaves alpha at 0: keep the alpha the surface had before */
            const DWORD *old = (const DWORD *)(t->mem + (size_t)y * t->pitch);
            for (int x = 0; x < t->w; x++) row[x] = (row[x] & 0xffffff) | (old[x] & 0xff000000u);
        }
        convert_row_from_bgra(t->fmt, row, t->mem + (size_t)y * t->pitch, t->w);
    }
    SelectObject(t->dc, t->old_bmp);
    DeleteDC(t->dc);
    DeleteObject(t->dib);
    t->dc = NULL; t->dib = NULL; t->dib_bits = NULL;
    t->dirty = 1;
    UNLOCK();
    return DD_OK;
}

/* ---- descriptions */
static HRESULT WINAPI s_GetSurfaceDesc(IDirectDrawSurface7 *This, LPDDSURFACEDESC2 d)
{
    TRACE("Surface::GetSurfaceDesc");
    if (!d) return DDERR_INVALIDPARAMS;
    fill_desc(surf_from(This), d);
    return DD_OK;
}

static HRESULT WINAPI s_GetPixelFormat(IDirectDrawSurface7 *This, LPDDPIXELFORMAT pf)
{
    TRACE("Surface::GetPixelFormat");
    if (!pf) return DDERR_INVALIDPARAMS;
    pf_from_fmt(surf_from(This)->fmt, pf);
    return DD_OK;
}

static HRESULT WINAPI s_GetCaps(IDirectDrawSurface7 *This, LPDDSCAPS2 c)
{
    Surf *s = surf_from(This);
    if (!c) return DDERR_INVALIDPARAMS;
    c->dwCaps = s->caps;
    /* callers may pass a 4-byte DDSCAPS: only the first field is guaranteed to exist */
    return DD_OK;
}

static HRESULT WINAPI s_SetColorKey(IDirectDrawSurface7 *This, DWORD flags, LPDDCOLORKEY k)
{
    Surf *s = surf_from(This);
    TRACE("Surface::SetColorKey");
    if (!(flags & DDCKEY_SRCBLT)) return DD_OK;
    LOCK();
    for (Surf *l = s->root; l; l = l->next) {
        l->has_ckey = k != NULL;
        if (k) { l->ckey_lo = k->dwColorSpaceLowValue; l->ckey_hi = (flags & DDCKEY_COLORSPACE) ? k->dwColorSpaceHighValue : k->dwColorSpaceLowValue; }
        l->dirty = 1;
    }
    UNLOCK();
    return DD_OK;
}

static HRESULT WINAPI s_GetColorKey(IDirectDrawSurface7 *This, DWORD flags, LPDDCOLORKEY k)
{
    Surf *s = surf_from(This);
    if (!(flags & DDCKEY_SRCBLT) || !s->has_ckey || !k) return DDERR_NOCOLORKEY;
    k->dwColorSpaceLowValue = s->ckey_lo;
    k->dwColorSpaceHighValue = s->ckey_hi;
    return DD_OK;
}

static HRESULT WINAPI s_IsLost(IDirectDrawSurface7 *This) { (void)This; return DD_OK; }
static HRESULT WINAPI s_Restore(IDirectDrawSurface7 *This) { (void)This; return DD_OK; }
static HRESULT WINAPI s_GetBltStatus(IDirectDrawSurface7 *This, DWORD f) { (void)This; (void)f; return DD_OK; }
static HRESULT WINAPI s_GetFlipStatus(IDirectDrawSurface7 *This, DWORD f) { (void)This; (void)f; return DD_OK; }
static HRESULT WINAPI s_AddOverlayDirtyRect(IDirectDrawSurface7 *This, LPRECT r) { (void)This; (void)r; return DDERR_UNSUPPORTED; }
static HRESULT WINAPI s_EnumOverlayZOrders(IDirectDrawSurface7 *This, DWORD f, LPVOID c, LPDDENUMSURFACESCALLBACK7 cb)
{ (void)This; (void)f; (void)c; (void)cb; return DD_OK; }
static HRESULT WINAPI s_GetClipper(IDirectDrawSurface7 *This, LPDIRECTDRAWCLIPPER *c) { (void)This; if (c) *c = NULL; return DDERR_NOCLIPPERATTACHED; }
static HRESULT WINAPI s_SetClipper(IDirectDrawSurface7 *This, LPDIRECTDRAWCLIPPER c) { (void)This; (void)c; return DD_OK; }
static HRESULT WINAPI s_GetOverlayPosition(IDirectDrawSurface7 *This, LPLONG x, LPLONG y) { (void)This; (void)x; (void)y; return DDERR_NOTAOVERLAYSURFACE; }
static HRESULT WINAPI s_SetOverlayPosition(IDirectDrawSurface7 *This, LONG x, LONG y) { (void)This; (void)x; (void)y; return DDERR_NOTAOVERLAYSURFACE; }
static HRESULT WINAPI s_GetPalette(IDirectDrawSurface7 *This, LPDIRECTDRAWPALETTE *p) { (void)This; if (p) *p = NULL; return DDERR_NOPALETTEATTACHED; }
static HRESULT WINAPI s_SetPalette(IDirectDrawSurface7 *This, LPDIRECTDRAWPALETTE p) { (void)This; (void)p; UNIMPL("Surface::SetPalette"); return DD_OK; }
static HRESULT WINAPI s_Initialize(IDirectDrawSurface7 *This, LPDIRECTDRAW dd, LPDDSURFACEDESC2 d) { (void)This; (void)dd; (void)d; return DDERR_ALREADYINITIALIZED; }
static HRESULT WINAPI s_UpdateOverlay(IDirectDrawSurface7 *This, LPRECT a, IDirectDrawSurface7 *b, LPRECT c, DWORD d, LPDDOVERLAYFX e)
{ (void)This; (void)a; (void)b; (void)c; (void)d; (void)e; return DDERR_UNSUPPORTED; }
static HRESULT WINAPI s_UpdateOverlayDisplay(IDirectDrawSurface7 *This, DWORD f) { (void)This; (void)f; return DDERR_UNSUPPORTED; }
static HRESULT WINAPI s_UpdateOverlayZOrder(IDirectDrawSurface7 *This, DWORD f, IDirectDrawSurface7 *r) { (void)This; (void)f; (void)r; return DDERR_UNSUPPORTED; }
static HRESULT WINAPI s_GetDDInterface(IDirectDrawSurface7 *This, LPVOID *out)
{
    Surf *s = surf_from(This);
    if (!out) return DDERR_INVALIDPARAMS;
    *out = s->dd;
    if (s->dd) IDirectDraw7_AddRef((IDirectDraw7 *)s->dd);
    return DD_OK;
}
static HRESULT WINAPI s_PageLock(IDirectDrawSurface7 *This, DWORD f) { (void)This; (void)f; return DD_OK; }
static HRESULT WINAPI s_PageUnlock(IDirectDrawSurface7 *This, DWORD f) { (void)This; (void)f; return DD_OK; }
static HRESULT WINAPI s_SetSurfaceDesc(IDirectDrawSurface7 *This, LPDDSURFACEDESC2 d, DWORD f)
{
    Surf *s = surf_from(This);
    (void)f;
    if (!d || !(d->dwFlags & DDSD_LPSURFACE)) return DDERR_INVALIDPARAMS;
    LOCK();
    if (s->own_mem) free(s->mem);
    s->mem = d->lpSurface;
    s->own_mem = 0;
    if (d->dwFlags & DDSD_PITCH) s->pitch = d->lPitch;
    s->dirty = 1;
    UNLOCK();
    return DD_OK;
}
static HRESULT WINAPI s_SetPrivateData(IDirectDrawSurface7 *This, REFGUID g, LPVOID d, DWORD n, DWORD f)
{ (void)This; (void)g; (void)d; (void)n; (void)f; UNIMPL("Surface::SetPrivateData"); return DD_OK; }
static HRESULT WINAPI s_GetPrivateData(IDirectDrawSurface7 *This, REFGUID g, LPVOID d, LPDWORD n)
{ (void)This; (void)g; (void)d; (void)n; return DDERR_NOTFOUND; }
static HRESULT WINAPI s_FreePrivateData(IDirectDrawSurface7 *This, REFGUID g) { (void)This; (void)g; return DD_OK; }
static HRESULT WINAPI s_GetUniquenessValue(IDirectDrawSurface7 *This, LPDWORD v) { if (v) *v = surf_from(This)->uniq; return DD_OK; }
static HRESULT WINAPI s_ChangeUniquenessValue(IDirectDrawSurface7 *This) { surf_from(This)->uniq++; return DD_OK; }
static HRESULT WINAPI s_SetPriority(IDirectDrawSurface7 *This, DWORD p) { surf_from(This)->priority = (LONG)p; return DD_OK; }
static HRESULT WINAPI s_GetPriority(IDirectDrawSurface7 *This, LPDWORD p) { if (p) *p = (DWORD)surf_from(This)->priority; return DD_OK; }
static HRESULT WINAPI s_SetLOD(IDirectDrawSurface7 *This, DWORD l) { (void)This; (void)l; return DD_OK; }
static HRESULT WINAPI s_GetLOD(IDirectDrawSurface7 *This, LPDWORD l) { (void)This; if (l) *l = 0; return DD_OK; }

IDirectDrawSurface7Vtbl surf_vtbl = {
    s_QueryInterface, s_AddRef, s_Release, s_AddAttachedSurface, s_AddOverlayDirtyRect, s_Blt, s_BltBatch, s_BltFast,
    s_DeleteAttachedSurface, s_EnumAttachedSurfaces, s_EnumOverlayZOrders, s_Flip, s_GetAttachedSurface,
    s_GetBltStatus, s_GetCaps, s_GetClipper, s_GetColorKey, s_GetDC, s_GetFlipStatus, s_GetOverlayPosition,
    s_GetPalette, s_GetPixelFormat, s_GetSurfaceDesc, s_Initialize, s_IsLost, s_Lock, s_ReleaseDC, s_Restore,
    s_SetClipper, s_SetColorKey, s_SetOverlayPosition, s_SetPalette, s_Unlock, s_UpdateOverlay,
    s_UpdateOverlayDisplay, s_UpdateOverlayZOrder, s_GetDDInterface, s_PageLock, s_PageUnlock, s_SetSurfaceDesc,
    s_SetPrivateData, s_GetPrivateData, s_FreePrivateData, s_GetUniquenessValue, s_ChangeUniquenessValue,
    s_SetPriority, s_GetPriority, s_SetLOD, s_GetLOD
};

/* ---- gamma control (applied while presenting) */
static HRESULT WINAPI g_QueryInterface(IDirectDrawGammaControl *This, REFIID iid, void **out)
{
    return s_QueryInterface((IDirectDrawSurface7 *)SURF_OF_GAMMA(This), iid, out);
}
static ULONG WINAPI g_AddRef(IDirectDrawGammaControl *This) { return s_AddRef((IDirectDrawSurface7 *)SURF_OF_GAMMA(This)); }
static ULONG WINAPI g_Release(IDirectDrawGammaControl *This) { return s_Release((IDirectDrawSurface7 *)SURF_OF_GAMMA(This)); }
static DDGAMMARAMP g_ramp;
static int g_ramp_set;
static HRESULT WINAPI g_GetGammaRamp(IDirectDrawGammaControl *This, DWORD f, LPDDGAMMARAMP r)
{
    (void)This; (void)f;
    if (!r) return DDERR_INVALIDPARAMS;
    if (!g_ramp_set)
        for (int i = 0; i < 256; i++) g_ramp.red[i] = g_ramp.green[i] = g_ramp.blue[i] = (WORD)(i * 257);
    *r = g_ramp;
    return DD_OK;
}
/* 3.2: the value to draw into the game's picture so that, after the game's gamma ramp, it shows as v */
int gamma_inverse(int ch, int v)
{
    if (!G.gamma_on) return v;
    const WORD *r = ch == 0 ? g_ramp.red : ch == 1 ? g_ramp.green : g_ramp.blue;
    int t = v * 257, i = 0;
    while (i < 255 && r[i] < t) i++;
    return i;
}
static HRESULT WINAPI g_SetGammaRamp(IDirectDrawGammaControl *This, DWORD f, LPDDGAMMARAMP r)
{
    (void)This; (void)f;
    if (!r) return DDERR_INVALIDPARAMS;
    LOCK();
    g_ramp = *r;
    g_ramp_set = 1;
    int identity = 1;
    DWORD lut[256];
    for (int i = 0; i < 256; i++) {
        if (abs((int)r->red[i] - i * 257) > 300 || abs((int)r->green[i] - i * 257) > 300 || abs((int)r->blue[i] - i * 257) > 300)
            identity = 0;
        lut[i] = 0xff000000u | ((DWORD)(r->blue[i] >> 8) << 16) | ((DWORD)(r->green[i] >> 8) << 8) | (DWORD)(r->red[i] >> 8);
    }
    if (!G.gamma_tex) {
        D3D11_TEXTURE1D_DESC td = { 256, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (SUCCEEDED(ID3D11Device_CreateTexture1D(G.dev, &td, NULL, &G.gamma_tex)))
            ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)G.gamma_tex, NULL, &G.gamma_srv);
    }
    if (G.gamma_tex) ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)G.gamma_tex, 0, NULL, lut, sizeof lut, 0);
    G.gamma_on = !identity && G.gamma_srv;
    UNLOCK();
    return DD_OK;
}
static IDirectDrawGammaControlVtbl gamma_vtbl = { g_QueryInterface, g_AddRef, g_Release, g_GetGammaRamp, g_SetGammaRamp };

/* ================================================================== clipper (windowed mode) */
static HRESULT WINAPI c_QueryInterface(IDirectDrawClipper *This, REFIID iid, void **out)
{
    if (IsEqualGUID(iid, &IID_IUnknown) || IsEqualGUID(iid, &IID_IDirectDrawClipper)) {
        *out = This; IDirectDrawClipper_AddRef(This); return S_OK;
    }
    *out = NULL;
    return E_NOINTERFACE;
}
static ULONG WINAPI c_AddRef(IDirectDrawClipper *This) { return (ULONG)InterlockedIncrement(&((Clip *)This)->ref); }
static ULONG WINAPI c_Release(IDirectDrawClipper *This)
{
    LONG n = InterlockedDecrement(&((Clip *)This)->ref);
    if (!n) free(This);
    return (ULONG)n;
}
static HRESULT WINAPI c_GetClipList(IDirectDrawClipper *This, LPRECT r, LPRGNDATA d, LPDWORD n) { (void)This; (void)r; (void)d; (void)n; return DDERR_NOCLIPLIST; }
static HRESULT WINAPI c_GetHWnd(IDirectDrawClipper *This, HWND *h) { if (h) *h = ((Clip *)This)->hwnd; return DD_OK; }
static HRESULT WINAPI c_Initialize(IDirectDrawClipper *This, LPDIRECTDRAW dd, DWORD f) { (void)This; (void)dd; (void)f; return DD_OK; }
static HRESULT WINAPI c_IsClipListChanged(IDirectDrawClipper *This, BOOL *b) { (void)This; if (b) *b = FALSE; return DD_OK; }
static HRESULT WINAPI c_SetClipList(IDirectDrawClipper *This, LPRGNDATA d, DWORD f) { (void)This; (void)d; (void)f; return DD_OK; }
static HRESULT WINAPI c_SetHWnd(IDirectDrawClipper *This, DWORD f, HWND h) { (void)f; ((Clip *)This)->hwnd = h; return DD_OK; }
static IDirectDrawClipperVtbl clip_vtbl = { c_QueryInterface, c_AddRef, c_Release, c_GetClipList, c_GetHWnd,
                                            c_Initialize, c_IsClipListChanged, c_SetClipList, c_SetHWnd };

/* ================================================================== IDirectDraw7 */
static DDraw *dd_from(IDirectDraw7 *p) { return (DDraw *)p; }

static HRESULT WINAPI d_QueryInterface(IDirectDraw7 *This, REFIID iid, void **out)
{
    DDraw *dd = dd_from(This);
    TRACE("DirectDraw::QueryInterface");
    if (!out) return E_POINTER;
    if (IsEqualGUID(iid, &IID_IUnknown) || IsEqualGUID(iid, &IID_IDirectDraw7)) {
        *out = This; IDirectDraw7_AddRef(This); return S_OK;
    }
    if (IsEqualGUID(iid, &IID_IDirect3D7)) return d3d7_query(dd, iid, out);
    *out = NULL;
    ee_log("DirectDraw::QueryInterface: unsupported interface %08lx", iid->Data1);
    return E_NOINTERFACE;
}
static ULONG WINAPI d_AddRef(IDirectDraw7 *This) { return (ULONG)InterlockedIncrement(&dd_from(This)->ref); }
static ULONG WINAPI d_Release(IDirectDraw7 *This)
{
    DDraw *dd = dd_from(This);
    LONG n = InterlockedDecrement(&dd->ref);
    if (n == 0) {
        LOCK();
        if (g_dd == dd) g_dd = NULL;
        UNLOCK();
        free(dd);
    }
    return (ULONG)(n < 0 ? 0 : n);
}
static HRESULT WINAPI d_Compact(IDirectDraw7 *This) { (void)This; return DD_OK; }
static HRESULT WINAPI d_CreateClipper(IDirectDraw7 *This, DWORD f, LPDIRECTDRAWCLIPPER *out, IUnknown *o)
{
    (void)This; (void)f; (void)o;
    Clip *c = calloc(1, sizeof *c);
    c->lpVtbl = &clip_vtbl;
    c->ref = 1;
    *out = (LPDIRECTDRAWCLIPPER)c;
    return DD_OK;
}
static HRESULT WINAPI d_CreatePalette(IDirectDraw7 *This, DWORD f, LPPALETTEENTRY e, LPDIRECTDRAWPALETTE *out, IUnknown *o)
{
    (void)This; (void)f; (void)e; (void)o;
    UNIMPL("DirectDraw::CreatePalette");
    if (out) *out = NULL;
    return DDERR_UNSUPPORTED;
}

static int display_fmt(DDraw *dd) { return dd->mode_bpp == 16 ? FMT_R5G6B5 : FMT_X8R8G8B8; }

static HRESULT WINAPI d_CreateSurface(IDirectDraw7 *This, LPDDSURFACEDESC2 d, IDirectDrawSurface7 **out, IUnknown *o)
{
    DDraw *dd = dd_from(This);
    (void)o;
    TRACE("DirectDraw::CreateSurface");
    if (!d || !out) return DDERR_INVALIDPARAMS;
    *out = NULL;
    DWORD caps = (d->dwFlags & DDSD_CAPS) ? d->ddsCaps.dwCaps : 0;
    DWORD caps2 = (d->dwFlags & DDSD_CAPS) && d->dwSize >= sizeof(DDSURFACEDESC2) ? d->ddsCaps.dwCaps2 : 0;
    int w = (d->dwFlags & DDSD_WIDTH) ? (int)d->dwWidth : 0, h = (d->dwFlags & DDSD_HEIGHT) ? (int)d->dwHeight : 0;
    int fmt = (d->dwFlags & DDSD_PIXELFORMAT) ? fmt_from_pf(&d->ddpfPixelFormat) : display_fmt(dd);
    LOCK();
    Surf *s;
    if (caps & DDSCAPS_PRIMARYSURFACE) {
        if (!dd->mode_w) {                       /* never set: use the desktop */
            dd->mode_w = G.mon.right - G.mon.left; dd->mode_h = G.mon.bottom - G.mon.top; dd->mode_bpp = 32;
        }
        backend_set_mode(dd, dd->mode_w, dd->mode_h);
        s = surf_new(dd, SK_PRIMARY, dd->mode_w, dd->mode_h, display_fmt(dd));
        s->caps = caps | DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM | DDSCAPS_VISIBLE | DDSCAPS_FRONTBUFFER;
        if ((caps & DDSCAPS_FLIP) || ((d->dwFlags & DDSD_BACKBUFFERCOUNT) && d->dwBackBufferCount)) {
            Surf *b = surf_new(dd, SK_BACK, dd->mode_w, dd->mode_h, display_fmt(dd));
            b->root = s;
            b->caps = (caps & ~(DDSCAPS_PRIMARYSURFACE | DDSCAPS_FRONTBUFFER | DDSCAPS_VISIBLE)) | DDSCAPS_BACKBUFFER |
                      DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM | DDSCAPS_3DDEVICE;
            s->next = b;
        }
        dd->primary = s;
        /* new surfaces start black, as after a real mode change (the HUD relies on it) */
        if (G.rtv) {
            float black[4] = { 0, 0, 0, 1 };
            ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.rtv, black);
            if (G.fr_rtv) ID3D11DeviceContext_ClearRenderTargetView(G.ctx, G.fr_rtv, black);
            if (G.dsv) ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
            if (G.ms_dsv) ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.ms_dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
            shadow_lz_clear(NULL);
        }
        ee_log("primary surface %dx%d, %s", s->w, s->h, s->next ? "with back buffer" : "no back buffer");
    } else if (caps & DDSCAPS_ZBUFFER) {
        if (fmt == FMT_UNKNOWN || fmt < FMT_Z16) fmt = FMT_Z24S8;
        s = surf_new(dd, SK_ZBUF, w ? w : dd->mode_w, h ? h : dd->mode_h, fmt);
        s->caps = caps | DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM;
    } else if (caps & DDSCAPS_TEXTURE) {
        if (fmt == FMT_UNKNOWN) { ee_log("texture with unsupported pixel format (flags %lx)", d->ddpfPixelFormat.dwFlags); fmt = FMT_A8R8G8B8; }
        if (w <= 0 || h <= 0) { UNLOCK(); return DDERR_INVALIDPARAMS; }
        int levels = 1;
        if (caps & DDSCAPS_MIPMAP) {
            int full = 1, mw = w, mh = h;
            while (mw > 1 || mh > 1) { mw = mw > 1 ? mw / 2 : 1; mh = mh > 1 ? mh / 2 : 1; full++; }
            levels = (d->dwFlags & DDSD_MIPMAPCOUNT) ? (int)d->dwMipMapCount : full;
            if (levels < 1) levels = 1;
            if (levels > full) levels = full;
        }
        s = surf_new(dd, SK_TEX, w, h, fmt);
        if (w == h && (w == 128 || w == 64) && levels == 1) {   /* 3.9: made by the game's minimap (RTSMiniMap, 0x5197dd..0x519b42)? */
            DWORD *sp = (DWORD *)__builtin_frame_address(0);
            MEMORY_BASIC_INFORMATION mi;
            if (VirtualQuery(sp, &mi, sizeof mi))
                for (int i = 0; i < 1024 && (BYTE *)(sp + i + 1) <= (BYTE *)mi.BaseAddress + mi.RegionSize; i++)
                    if (sp[i] >= 0x5197dd && sp[i] < 0x519b42) {
                        s->minimap = 1;
                        ee_log("minimap texture %dx%d: shown smoother at 512 x 512", w, h);
                        break;
                    }
        }
        s->caps = caps | DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM;
        s->caps2 = caps2;
        s->levels = levels;
        Surf *prev = s;
        int lw = w, lh = h;
        for (int l = 1; l < levels; l++) {
            lw = lw > 1 ? lw / 2 : 1; lh = lh > 1 ? lh / 2 : 1;
            Surf *m = surf_new(dd, SK_TEX, lw, lh, fmt);
            m->root = s;
            m->level = l;
            m->levels = levels;
            m->caps = (s->caps & ~DDSCAPS_COMPLEX) | DDSCAPS_MIPMAP;
            m->caps2 = caps2 | DDSCAPS2_MIPMAPSUBLEVEL;
            prev->next = m;
            prev = m;
        }
        for (Surf *l = s; l; l = l->next) { surf_alloc(l); l->dirty = 1; }
        if (d->dwFlags & DDSD_CKSRCBLT) {
            for (Surf *l = s; l; l = l->next) {
                l->has_ckey = 1; l->ckey_lo = d->ddckCKSrcBlt.dwColorSpaceLowValue; l->ckey_hi = d->ddckCKSrcBlt.dwColorSpaceHighValue;
            }
        }
    } else {
        if (fmt == FMT_UNKNOWN) fmt = display_fmt(dd);
        if (w <= 0 || h <= 0) { UNLOCK(); return DDERR_INVALIDPARAMS; }
        s = surf_new(dd, SK_PLAIN, w, h, fmt);
        s->caps = caps | ((caps & DDSCAPS_SYSTEMMEMORY) ? 0 : DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM);
        if (caps & DDSCAPS_3DDEVICE) ee_log("off-screen 3D render target %dx%d requested (drawn as plain surface)", w, h);
        if (d->dwFlags & DDSD_LPSURFACE) {
            s->mem = d->lpSurface;
            s->own_mem = 0;
            if (d->dwFlags & DDSD_PITCH) s->pitch = d->lPitch;
        } else surf_alloc(s);
        if (d->dwFlags & DDSD_CKSRCBLT) {
            s->has_ckey = 1; s->ckey_lo = d->ddckCKSrcBlt.dwColorSpaceLowValue; s->ckey_hi = d->ddckCKSrcBlt.dwColorSpaceHighValue;
        }
    }
    UNLOCK();
    *out = (IDirectDrawSurface7 *)s;
    return DD_OK;
}

static HRESULT WINAPI d_DuplicateSurface(IDirectDraw7 *This, IDirectDrawSurface7 *s, IDirectDrawSurface7 **o)
{ (void)This; (void)s; (void)o; UNIMPL("DirectDraw::DuplicateSurface"); return DDERR_UNSUPPORTED; }

static const int std_modes[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 720 }, { 1280, 960 },
    { 1280, 1024 }, { 1366, 768 }, { 1600, 900 }, { 1600, 1200 }, { 1680, 1050 }, { 1920, 1080 }, { 1920, 1200 },
    { 2560, 1080 }, { 2560, 1440 }, { 2560, 1600 }, { 3440, 1440 }, { 3840, 2160 } };

static HRESULT WINAPI d_EnumDisplayModes(IDirectDraw7 *This, DWORD flags, LPDDSURFACEDESC2 filt, LPVOID ctx, LPDDENUMMODESCALLBACK2 cb)
{
    (void)This; (void)flags;
    TRACE("DirectDraw::EnumDisplayModes");
    if (!cb) return DDERR_INVALIDPARAMS;
    int mw = G.mon.right - G.mon.left, mh = G.mon.bottom - G.mon.top;
    int list[32][2], n = 0;
    for (unsigned i = 0; i < sizeof std_modes / sizeof std_modes[0]; i++) {
        int w = std_modes[i][0], h = std_modes[i][1];
        if ((w <= mw && h <= mh) || w <= 1024 || (w == 2560 && h == 1440)) { list[n][0] = w; list[n][1] = h; n++; }
    }
    int have = 0;
    for (int i = 0; i < n; i++) have |= list[i][0] == mw && list[i][1] == mh;
    if (!have && n < 32) { list[n][0] = mw; list[n][1] = mh; n++; }
    for (int b = 0; b < 2; b++) {
        int bpp = b ? 32 : 16;
        for (int i = 0; i < n; i++) {
            if (filt && (filt->dwFlags & DDSD_WIDTH) && filt->dwWidth != (DWORD)list[i][0]) continue;
            if (filt && (filt->dwFlags & DDSD_HEIGHT) && filt->dwHeight != (DWORD)list[i][1]) continue;
            if (filt && (filt->dwFlags & DDSD_PIXELFORMAT) && filt->ddpfPixelFormat.dwRGBBitCount != (DWORD)bpp) continue;
            DDSURFACEDESC2 d;
            memset(&d, 0, sizeof d);
            d.dwSize = sizeof d;
            d.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_PITCH | DDSD_REFRESHRATE;
            d.dwWidth = (DWORD)list[i][0];
            d.dwHeight = (DWORD)list[i][1];
            d.lPitch = list[i][0] * bpp / 8;
            d.dwRefreshRate = 60;
            pf_from_fmt(bpp == 16 ? FMT_R5G6B5 : FMT_X8R8G8B8, &d.ddpfPixelFormat);
            if (cb(&d, ctx) == DDENUMRET_CANCEL) return DD_OK;
        }
    }
    return DD_OK;
}

static HRESULT WINAPI d_EnumSurfaces(IDirectDraw7 *This, DWORD f, LPDDSURFACEDESC2 d, LPVOID c, LPDDENUMSURFACESCALLBACK7 cb)
{ (void)This; (void)f; (void)d; (void)c; (void)cb; UNIMPL("DirectDraw::EnumSurfaces"); return DD_OK; }
static HRESULT WINAPI d_FlipToGDISurface(IDirectDraw7 *This) { (void)This; return DD_OK; }

static void fill_ddcaps(LPDDCAPS c)
{
    if (!c) return;
    DWORD size = c->dwSize ? c->dwSize : sizeof(DDCAPS);
    if (size > sizeof(DDCAPS)) size = sizeof(DDCAPS);
    DDCAPS t;
    memset(&t, 0, sizeof t);
    t.dwSize = size;
    t.dwCaps = DDCAPS_3D | DDCAPS_BLT | DDCAPS_BLTCOLORFILL | DDCAPS_BLTSTRETCH | DDCAPS_COLORKEY | DDCAPS_BLTDEPTHFILL |
               DDCAPS_CANBLTSYSMEM | DDCAPS_GDI | DDCAPS_ALPHA | DDCAPS_COLORKEYHWASSIST;
    t.dwCaps2 = DDCAPS2_CANRENDERWINDOWED | DDCAPS2_WIDESURFACES | DDCAPS2_FLIPNOVSYNC | DDCAPS2_FLIPINTERVAL |
                DDCAPS2_NOPAGELOCKREQUIRED | DDCAPS2_PRIMARYGAMMA;
    t.dwCKeyCaps = DDCKEYCAPS_SRCBLT;
    t.dwFXCaps = DDFXCAPS_BLTSTRETCHX | DDFXCAPS_BLTSTRETCHY | DDFXCAPS_BLTSHRINKX | DDFXCAPS_BLTSHRINKY;
    DWORD vram = G.vram > 0x40000000u || !G.vram ? 0x40000000u : (DWORD)G.vram;
    t.dwVidMemTotal = vram;
    t.dwVidMemFree = vram - vram / 8;
    t.ddsCaps.dwCaps = DDSCAPS_3DDEVICE | DDSCAPS_BACKBUFFER | DDSCAPS_COMPLEX | DDSCAPS_FLIP | DDSCAPS_FRONTBUFFER |
                       DDSCAPS_OFFSCREENPLAIN | DDSCAPS_PRIMARYSURFACE | DDSCAPS_SYSTEMMEMORY | DDSCAPS_TEXTURE |
                       DDSCAPS_VIDEOMEMORY | DDSCAPS_ZBUFFER | DDSCAPS_MIPMAP | DDSCAPS_LOCALVIDMEM;
    memcpy(c, &t, size);
}

static HRESULT WINAPI d_GetCaps(IDirectDraw7 *This, LPDDCAPS hal, LPDDCAPS hel)
{
    (void)This;
    TRACE("DirectDraw::GetCaps");
    fill_ddcaps(hal);
    fill_ddcaps(hel);
    return DD_OK;
}

static HRESULT WINAPI d_GetDisplayMode(IDirectDraw7 *This, LPDDSURFACEDESC2 d)
{
    DDraw *dd = dd_from(This);
    if (!d) return DDERR_INVALIDPARAMS;
    DWORD size = d->dwSize == sizeof(DDSURFACEDESC) ? sizeof(DDSURFACEDESC) : sizeof(DDSURFACEDESC2);
    DDSURFACEDESC2 t;
    memset(&t, 0, sizeof t);
    int w = dd->mode_w ? dd->mode_w : G.mon.right - G.mon.left, h = dd->mode_h ? dd->mode_h : G.mon.bottom - G.mon.top;
    int bpp = dd->mode_bpp ? dd->mode_bpp : 32;
    t.dwSize = size;
    t.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_PITCH | DDSD_REFRESHRATE;
    t.dwWidth = (DWORD)w; t.dwHeight = (DWORD)h; t.lPitch = w * bpp / 8; t.dwRefreshRate = 60;
    pf_from_fmt(bpp == 16 ? FMT_R5G6B5 : FMT_X8R8G8B8, &t.ddpfPixelFormat);
    memcpy(d, &t, size);
    return DD_OK;
}

static HRESULT WINAPI d_GetFourCCCodes(IDirectDraw7 *This, LPDWORD n, LPDWORD c) { (void)This; (void)c; if (n) *n = 0; return DD_OK; }
static HRESULT WINAPI d_GetGDISurface(IDirectDraw7 *This, IDirectDrawSurface7 **s)
{
    DDraw *dd = dd_from(This);
    if (!s) return DDERR_INVALIDPARAMS;
    *s = (IDirectDrawSurface7 *)dd->primary;
    if (!*s) return DDERR_NOTFOUND;
    IDirectDrawSurface7_AddRef(*s);
    return DD_OK;
}
static HRESULT WINAPI d_GetMonitorFrequency(IDirectDraw7 *This, LPDWORD f) { (void)This; if (f) *f = 60; return DD_OK; }
static HRESULT WINAPI d_GetScanLine(IDirectDraw7 *This, LPDWORD l) { (void)This; if (l) *l = 0; return DD_OK; }
static HRESULT WINAPI d_GetVerticalBlankStatus(IDirectDraw7 *This, LPBOOL b) { (void)This; if (b) *b = TRUE; return DD_OK; }
static HRESULT WINAPI d_Initialize(IDirectDraw7 *This, GUID *g) { (void)This; (void)g; return DDERR_ALREADYINITIALIZED; }
static HRESULT WINAPI d_RestoreDisplayMode(IDirectDraw7 *This) { (void)This; return DD_OK; }

static HRESULT WINAPI d_SetCooperativeLevel(IDirectDraw7 *This, HWND hwnd, DWORD flags)
{
    DDraw *dd = dd_from(This);
    TRACE("DirectDraw::SetCooperativeLevel");
    LOCK();
    if (hwnd) dd->hwnd = hwnd;
    dd->coop = flags;
    if (hwnd && (flags & DDSCL_FULLSCREEN)) make_borderless(hwnd);
    ee_log("cooperative level %08lx on window %p", flags, hwnd);
    UNLOCK();
    return DD_OK;
}

static HRESULT WINAPI d_SetDisplayMode(IDirectDraw7 *This, DWORD w, DWORD h, DWORD bpp, DWORD rate, DWORD flags)
{
    DDraw *dd = dd_from(This);
    (void)rate; (void)flags;
    TRACE("DirectDraw::SetDisplayMode");
    LOCK();
    dd->mode_w = (int)w; dd->mode_h = (int)h; dd->mode_bpp = bpp == 16 ? 16 : 32;
    if (dd->hwnd && (dd->coop & DDSCL_FULLSCREEN)) make_borderless(dd->hwnd);
    int ok = backend_set_mode(dd, (int)w, (int)h);
    if (dd->primary) {                      /* the surfaces follow the mode, like after a real mode change */
        Surf *p = dd->primary;
        p->w = (int)w; p->h = (int)h; p->fmt = display_fmt(dd); p->bpp = fmt_bpp(p->fmt); p->pitch = (int)w * p->bpp / 8;
        if (p->next) {
            Surf *b = p->next;
            if (b->own_mem) { free(b->mem); b->mem = NULL; }
            b->w = p->w; b->h = p->h; b->fmt = p->fmt; b->bpp = p->bpp; b->pitch = p->pitch;
        }
    }
    ee_log("SetDisplayMode %lux%lu %lu bpp", w, h, bpp);
    UNLOCK();
    return ok ? DD_OK : DDERR_GENERIC;
}

static HRESULT WINAPI d_WaitForVerticalBlank(IDirectDraw7 *This, DWORD f, HANDLE e) { (void)This; (void)f; (void)e; return DD_OK; }

static HRESULT WINAPI d_GetAvailableVidMem(IDirectDraw7 *This, LPDDSCAPS2 c, LPDWORD total, LPDWORD freem)
{
    (void)This; (void)c;
    DWORD vram = G.vram > 0x40000000u || !G.vram ? 0x40000000u : (DWORD)G.vram;
    if (total) *total = vram;
    if (freem) *freem = vram - vram / 8;
    return DD_OK;
}
static HRESULT WINAPI d_GetSurfaceFromDC(IDirectDraw7 *This, HDC dc, IDirectDrawSurface7 **s) { (void)This; (void)dc; (void)s; return DDERR_NOTFOUND; }
static HRESULT WINAPI d_RestoreAllSurfaces(IDirectDraw7 *This) { (void)This; return DD_OK; }
static HRESULT WINAPI d_TestCooperativeLevel(IDirectDraw7 *This) { (void)This; return DD_OK; }
static HRESULT WINAPI d_GetDeviceIdentifier(IDirectDraw7 *This, LPDDDEVICEIDENTIFIER2 id, DWORD f)
{
    (void)This; (void)f;
    if (!id) return DDERR_INVALIDPARAMS;
    memset(id, 0, sizeof *id);
    snprintf(id->szDriver, sizeof id->szDriver, "ee2k_d3d11.dll");
    snprintf(id->szDescription, sizeof id->szDescription, "%s (EE2K Direct3D 11)", G.adapter[0] ? G.adapter : "Direct3D 11");
    id->liDriverVersion.QuadPart = 0x0006000E00000001LL;
    id->dwVendorId = G.vendor;
    id->dwDeviceId = G.device_id;
    id->dwWHQLLevel = 1;
    return DD_OK;
}
static HRESULT WINAPI d_StartModeTest(IDirectDraw7 *This, LPSIZE m, DWORD n, DWORD f) { (void)This; (void)m; (void)n; (void)f; return DDERR_UNSUPPORTED; }
static HRESULT WINAPI d_EvaluateMode(IDirectDraw7 *This, DWORD f, DWORD *t) { (void)This; (void)f; (void)t; return DDERR_UNSUPPORTED; }

static IDirectDraw7Vtbl dd_vtbl = {
    d_QueryInterface, d_AddRef, d_Release, d_Compact, d_CreateClipper, d_CreatePalette, d_CreateSurface,
    d_DuplicateSurface, d_EnumDisplayModes, d_EnumSurfaces, d_FlipToGDISurface, d_GetCaps, d_GetDisplayMode,
    d_GetFourCCCodes, d_GetGDISurface, d_GetMonitorFrequency, d_GetScanLine, d_GetVerticalBlankStatus,
    d_Initialize, d_RestoreDisplayMode, d_SetCooperativeLevel, d_SetDisplayMode, d_WaitForVerticalBlank,
    d_GetAvailableVidMem, d_GetSurfaceFromDC, d_RestoreAllSurfaces, d_TestCooperativeLevel,
    d_GetDeviceIdentifier, d_StartModeTest, d_EvaluateMode
};

/* ================================================================== DDRAW.dll replacements */
static HRESULT WINAPI my_DirectDrawCreateEx(GUID *guid, void **out, REFIID iid, IUnknown *outer)
{
    (void)guid; (void)outer;
    if (!out) return DDERR_INVALIDPARAMS;
    *out = NULL;
    if (!IsEqualGUID(iid, &IID_IDirectDraw7)) return DDERR_INVALIDPARAMS;
    if (!backend_init()) return DDERR_NODIRECTDRAWHW;
    DDraw *dd = calloc(1, sizeof *dd);
    dd->lpVtbl = &dd_vtbl;
    dd->d3dVtbl = &d3d7_vtbl;
    dd->ref = 1;
    LOCK();
    g_dd = dd;
    UNLOCK();
    *out = dd;
    ee_log("DirectDrawCreateEx -> Re-Vision Direct3D 11 backend");
    return DD_OK;
}

static HRESULT WINAPI my_DirectDrawEnumerateA(LPDDENUMCALLBACKA cb, LPVOID ctx)
{
    if (cb) cb(NULL, "Primary Display Driver", "display", ctx);
    return DD_OK;
}

static HRESULT WINAPI my_DirectDrawEnumerateExA(LPDDENUMCALLBACKEXA cb, LPVOID ctx, DWORD flags)
{
    (void)flags;
    if (cb) cb(NULL, "Primary Display Driver", "display", ctx, NULL);
    return DD_OK;
}

static LONG WINAPI my_ChangeDisplaySettingsA(DEVMODEA *dm, DWORD flags)
{
    /* the game switches the desktop for its intro (640x480) and back; the backend scales instead */
    (void)flags;
    if (dm) ee_log("ChangeDisplaySettings %lux%lu ignored (the Direct3D 11 backend scales instead)", dm->dmPelsWidth, dm->dmPelsHeight);
    return DISP_CHANGE_SUCCESSFUL;
}

/* 3.5: careful with every pointer - NeoEE's exe has its import names and addresses in one array
   (OriginalFirstThunk == FirstThunk), so once loaded the names are gone: then the import is found by
   its address instead (crashed at the start on Windows: "read of address 744372e2"). */
static int iat_readable(const void *p, size_t n)
{
    MEMORY_BASIC_INFORMATION mi;
    if (!p || !VirtualQuery(p, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    return (const BYTE *)p + n <= (const BYTE *)mi.BaseAddress + mi.RegionSize;
}
static int iat_name_is(const BYTE *b, DWORD rva, const char *want)
{
    const char *s = (const char *)(b + rva);
    size_t n = strlen(want);
    return rva && iat_readable(s, n + 1) && !_strnicmp(s, want, n) && !s[n];
}
/* every import of dll!fn in mod -> repl (or, with get, only finds it); the number of slots */
static int iat_walk(HMODULE mod, const char *dll, const char *fn, void *repl)
{
    BYTE *b = (BYTE *)mod;
    if (!b || !iat_readable(b, 0x400)) return 0;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    if (!iat_readable(nt, sizeof *nt)) return 0;
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return 0;
    int n = 0;
    for (IMAGE_IMPORT_DESCRIPTOR *imp = (IMAGE_IMPORT_DESCRIPTOR *)(b + dir.VirtualAddress);
         iat_readable(imp, sizeof *imp) && imp->Name; imp++) {
        if (!iat_name_is(b, imp->Name, dll)) continue;
        int by_name = imp->OriginalFirstThunk && imp->OriginalFirstThunk != imp->FirstThunk;
        void *target = NULL;
        if (!by_name) {                                   /* the names are gone: by the function's address */
            HMODULE dm = GetModuleHandleA(dll);
            target = dm ? (void *)GetProcAddress(dm, fn) : NULL;
            if (!target) continue;
        }
        IMAGE_THUNK_DATA *names = (IMAGE_THUNK_DATA *)(b + (by_name ? imp->OriginalFirstThunk : imp->FirstThunk));
        IMAGE_THUNK_DATA *iat = (IMAGE_THUNK_DATA *)(b + imp->FirstThunk);
        for (; iat_readable(iat, sizeof *iat) && iat_readable(names, sizeof *names) && names->u1.AddressOfData; names++, iat++) {
            if (by_name) {
                if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
                const IMAGE_IMPORT_BY_NAME *ibn = (const IMAGE_IMPORT_BY_NAME *)(b + names->u1.AddressOfData);
                if (!iat_readable(ibn, 2) || !iat_name_is(b, names->u1.AddressOfData + 2, fn)) continue;
            } else if (iat->u1.Function != (ULONG_PTR)target) continue;
            DWORD old;
            if (!VirtualProtect(&iat->u1.Function, sizeof(void *), PAGE_READWRITE, &old)) continue;
            iat->u1.Function = (ULONG_PTR)repl;
            VirtualProtect(&iat->u1.Function, sizeof(void *), old, &old);
            n++;
        }
    }
    return n;
}
int ee_patch_iat(HMODULE mod, const char *dll, const char *fn, void *repl)
{
    return iat_walk(mod, dll, fn, repl);
}

int ee2k_d3d11_available(void)
{
    return backend_init();
}

void ee2k_d3d11_patch_imports(HMODULE base)
{
    int n = iat_walk(base, "DDRAW.dll", "DirectDrawCreateEx", (void *)my_DirectDrawCreateEx) +
            iat_walk(base, "DDRAW.dll", "DirectDrawEnumerateA", (void *)my_DirectDrawEnumerateA) +
            iat_walk(base, "DDRAW.dll", "DirectDrawEnumerateExA", (void *)my_DirectDrawEnumerateExA);
    ee_log("original renderer: %d DirectDraw imports now use the Direct3D 11 backend", n);
    int m = ee_patch_iat(GetModuleHandleA(NULL), "user32.dll", "ChangeDisplaySettingsA", (void *)my_ChangeDisplaySettingsA);
    ee_log("game: %d desktop mode switches redirected", m);
    text_init(base);                                  /* stage 4: sharp text */
}
