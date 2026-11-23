/* panel.c - Re-Vision 3.1: the settings panel inside the game (F12)
 *
 * F12 opens a panel over the game to change the frame-rate limit and counter, vertical sync,
 * anti-aliasing, shadows, ambient occlusion, the world look, water and weather, and (3.3) the
 * living-world switches: fire light, heat shimmer, soft smoke, wind, cloud shadows, wet & snow, terrain detail. Every change is
 * seen at once; closing the panel (Done, F12 or Esc) saves the settings in ee2k_renderer.ini,
 * changing only the values (comments stay), the same way the launcher does.
 *
 * Input: the game reads the mouse and keyboard with DirectInput. While the panel is open the
 * DirectInput devices hand the game no input (the panel uses it), and F12 never reaches the game.
 * This is done by replacing GetDeviceState / GetDeviceData in DirectInput's device method table.
 * The panel is drawn on the window's picture only, never into the game's own buffers.
 */
#define DIRECTINPUT_VERSION 0x0700
#include "d3d11_backend.h"
#include <dinput.h>
#include <stdlib.h>

/* ------------------------------------------------------------------ settings rows */
enum { P_FPS, P_COUNTER, P_VSYNC, P_PRESET, P_AA, P_SHADOWS, P_AO, P_WORLD, P_WATER, P_WEATHER, P_ROWS };
typedef struct { const wchar_t *label; int n; const wchar_t *opt[6]; const wchar_t *hint; } PRow;
static const PRow rows[P_ROWS] = {
    { L"Frame rate limit", 6, { L"60", L"120", L"144", L"165", L"240", L"No limit" },
      L"The highest frame rate the game runs at. A limit at or below your monitor's rate keeps the game smooth, cooler and quieter." },
    { L"Frame rate counter", 2, { L"Off", L"On" }, L"Shows the frame rate in the top-left corner while you play." },
    { L"Vertical sync", 2, { L"Off", L"On" }, L"Waits for each refresh of the monitor: no tearing, and never faster than the monitor." },
    { L"Quality preset", 4, { L"Low", L"Medium", L"High", L"Ultra" },
      L"Low for older PCs, Medium without the costly extras, High is the normal Re-Vision look, Ultra adds 8x anti-aliasing and sharper shadows." },
    { L"Anti-aliasing", 4, { L"Off", L"2x", L"4x", L"8x" }, L"Smooths the stair-stepped edges of units, buildings, walls and trees." },
    { L"Shadows", 3, { L"Off", L"On", L"Ultra" }, L"Real sun shadows of units, buildings and trees. Ultra: a sharper shadow map with softer edges." },
    { L"Ambient occlusion", 2, { L"Off", L"On" }, L"Soft contact shading on the ground around everything that stands on it." },
    { L"World look", 2, { L"Off", L"On" },
      L"Colour per age, a soft glow on bright areas, distance haze and per-pixel lighting with highlights on units and buildings." },
    { L"Water", 2, { L"Classic", L"Enhanced" }, L"Enhanced: moving waves, reflections, sun glints and foam along the shore." },
    { L"Weather", 4, { L"Off", L"Auto", L"Snow", L"Rain" },
      L"Auto: snow on winter maps and a rain shower now and then on grass maps. Snow or Rain: always, on every map." },
};
static const int fps_vals[6] = { 60, 120, 144, 165, 240, 0 };
static const int presets[4][6] = { { 0, 0, 0, 0, 0, 0 }, { 1, 1, 0, 1, 1, 1 }, { 2, 1, 1, 1, 1, 1 }, { 3, 2, 1, 1, 1, 1 } };
static const wchar_t *preset_names[4] = { L"Low", L"Medium", L"High", L"Ultra" };

/* 3.3: the living-world effects, one switch each, in a row of their own under the others */
#define NCHIP 7
static const struct { const wchar_t *label; const char *key; const wchar_t *hint; } chips[NCHIP] = {
    { L"Fire light", "FireLight", L"Burning buildings, torches, fire arrows and cannon fire light up the ground and units around them, with a flicker." },
    { L"Heat shimmer", "HeatShimmer", L"The air above fires ripples, as heat does." },
    { L"Soft smoke", "SoftSmoke", L"Smoke, dust and flames fade out where they meet the ground and walls: no hard cut lines." },
    { L"Wind", "Wind", L"Trees sway in the wind, stronger while it rains." },
    { L"Cloud shadows", "CloudShadows", L"Shadows of clouds drift slowly across the map." },
    { L"Wet & snow", "GroundWeather", L"Snow settles on roofs, trees, rocks and the ground while it snows; after rain the ground is darker, with shiny puddles, and then dries." },
    { L"Terrain detail", "TerrainDetail", L"Depth and bumps on grass, dirt, rock and cliffs, lit by the sun. Strongest when you zoom in." },
};
static int s_chip[NCHIP];
static float s_chip_k[NCHIP] = { 1, 1, 1, 1, 1, 1, 1 };   /* the strengths to go back to */
static int s_chip_foc;
static float chip_get(int k)
{
    switch (k) {
    case 0: return cfg.fire_light; case 1: return cfg.heat_shimmer; case 2: return (float)cfg.soft_particles; case 3: return cfg.wind;
    case 4: return cfg.cloud_shadows; case 5: return (float)cfg.ground_weather; default: return cfg.terrain_detail;
    }
}
static void chip_put(int k, float v)
{
    switch (k) {
    case 0: cfg.fire_light = v; break; case 1: cfg.heat_shimmer = v; break; case 2: cfg.soft_particles = v > 0; break;
    case 3: cfg.wind = v; break; case 4: cfg.cloud_shadows = v; break; case 5: cfg.ground_weather = v > 0; break;
    default: cfg.terrain_detail = v; break;
    }
}
#define P_CHIPS P_ROWS                  /* the focus / hover row of the switches */

static int s_sel[P_ROWS];
static int s_preset_base = -1;
static float s_epoch = 1.0f, s_bloom = 0.35f, s_haze = 1.0f;   /* the world-look strengths to go back to */
static volatile LONG s_open;            /* the panel is shown (DirectInput gives the game nothing) */
static volatile double s_block_until;   /* input stays away from the game a moment after closing */
static int s_changed, s_rebuild;
static int s_focus = 0;                 /* the row the arrow keys work on */
static int s_hover_row = -1, s_hover_opt = -1, s_hover_done;
static float s_cx, s_cy;                /* the panel's cursor, in window pixels */
static POINT s_last_sys;
HWND g_panel_hwnd;                      /* the game's window (client coordinates for the cursor) */

/* ------------------------------------------------------------------ DirectInput */
typedef HRESULT (WINAPI *gds_fn)(void *, DWORD, void *);
typedef HRESULT (WINAPI *gdd_fn)(void *, DWORD, DIDEVICEOBJECTDATA *, DWORD *, DWORD);
static gds_fn o_gds[2];
static gdd_fn o_gdd[2];
static void **s_vt[2];
static struct { void *dev; int type; } s_devs[16];   /* 1 mouse, 2 keyboard, 3 other */
static volatile LONG s_mdx, s_mdy;      /* mouse movement while the panel is open */
static volatile LONG s_mouse_seen, s_kbd_seen;
/* key and button presses for the panel: a small queue filled by the input thread */
static volatile LONG s_qh, s_qt;
static int s_q[64];                     /* 1..255 scan code, 0x1000 = left button down */
static BYTE s_kstate[256];              /* last keyboard state seen with GetDeviceState */
static int s_mbtn;
int mi_click(void);                     /* matchinfo.c: a click on the match information (speed buttons) */
/* graphs.c (3.5): the match report over the game's statistics takes the mouse and keys like the panel */
int graphs_capture(void);
void graphs_click(float wx, float wy);
void graphs_key(int dik);
int graphs_button_click(int gx, int gy);
void graphs_draw(int W, int H, float cx, float cy);
extern int g_cursor_x, g_cursor_y;
int techtree_capture(void);                 /* 3.9: the tech tree (techtree.c) */
void techtree_toggle(void);
void techtree_key(int dik);
void techtree_click(float wx, float wy);
void techtree_draw(int W, int H);
int techtree_key_code(int *vk);
static int capturing(void) { return s_open || graphs_capture() || techtree_capture(); }
int mi_alert_click(int gx, int gy);
int mi_alert_key(void);
static int home_was;
int modes_click(int gx, int gy);         /* gamemodes.c: the Mode list on the game setup screen (3.9.8) */
static int ui_click(void) { return modes_click(g_cursor_x, g_cursor_y) || mi_click() || graphs_button_click(g_cursor_x, g_cursor_y) || mi_alert_click(g_cursor_x, g_cursor_y); }
static int s_eat_up, s_eat_state;

static CRITICAL_SECTION s_qcs;
static volatile LONG s_qcs_ok;
static double s_key_t[0x1001];          /* when each key was last queued: a press seen by two input paths counts once */
static void q_push(int v)
{
    if (!s_qcs_ok) return;
    EnterCriticalSection(&s_qcs);
    double now = ee_now();
    if (v >= 0 && v <= 0x1000 && now - s_key_t[v] < 150.0) { LeaveCriticalSection(&s_qcs); return; }
    if (v >= 0 && v <= 0x1000) s_key_t[v] = now;
    LONG h = s_qh;
    if (((h + 1) & 63) != (s_qt & 63)) { s_q[h & 63] = v; s_qh = (h + 1) & 63; }
    LeaveCriticalSection(&s_qcs);
}
static int q_pop(void)
{
    if (!s_qcs_ok) return -1;
    EnterCriticalSection(&s_qcs);
    int v = -1;
    if (s_qt != s_qh) { v = s_q[s_qt & 63]; s_qt = (s_qt + 1) & 63; }
    LeaveCriticalSection(&s_qcs);
    return v;
}

static int blocking(void) { return capturing() || ee_now() < s_block_until; }

/* 3.5.1: for the freeze check (diag.c) */
volatile LONG g_diag_mouse_reads, g_diag_key_reads, g_diag_clicks, g_diag_clicks_kept, g_diag_msg_clicks;
int panel_diag_state(int *panel_open, int *report_open, int *paused)
{
    *panel_open = s_open != 0;
    *report_open = graphs_capture();
    *paused = ee_now() < s_block_until;
    return 0;
}

static int dev_type(void *d)
{
    for (int i = 0; i < 16; i++) if (s_devs[i].dev == d) return s_devs[i].type;
    DIDEVCAPS c;
    memset(&c, 0, sizeof c);
    c.dwSize = sizeof c;
    int t = 3;
    if (SUCCEEDED(IDirectInputDevice_GetCapabilities((IDirectInputDeviceA *)d, &c))) {
        int k = c.dwDevType & 0xff;
        if (k == DIDEVTYPE_MOUSE || k == 0x12) t = 1;
        else if (k == DIDEVTYPE_KEYBOARD || k == 0x13) t = 2;
    }
    for (int i = 0; i < 16; i++) if (!s_devs[i].dev) { s_devs[i].dev = d; s_devs[i].type = t; break; }
    return t;
}

static int vt_index(void *d) { void **vt = *(void ***)d; return vt == s_vt[1] ? 1 : 0; }

static HRESULT WINAPI hk_gds(void *d, DWORD cb, void *data)
{
    HRESULT hr = o_gds[vt_index(d)](d, cb, data);
    if (FAILED(hr) || !data) return hr;
    if (cb == 256) {                                   /* keyboard */
        BYTE *k = data;
        s_kbd_seen = 1;
        InterlockedIncrement(&g_diag_key_reads);
        for (int i = 1; i < 256; i++) {
            if ((k[i] & 0x80) && !(s_kstate[i] & 0x80) && (capturing() || i == DIK_F12 || i == techtree_key_code(NULL))) q_push(i);
            s_kstate[i] = k[i];
        }
        k[DIK_F12] = 0;
        if (techtree_key_code(NULL)) k[techtree_key_code(NULL)] = 0;
        {   /* 3.9: Home looks at the last attack (only kept from the game while an alert is up) */
            static int home_eat;
            if ((k[DIK_HOME] & 0x80) && !home_was && !capturing()) home_eat = mi_alert_key();
            home_was = k[DIK_HOME] & 0x80;
            if (!home_was) home_eat = 0;
            if (home_eat) k[DIK_HOME] = 0;
        }
        if (blocking()) memset(data, 0, cb);
    } else if (cb == sizeof(DIMOUSESTATE) || cb == sizeof(DIMOUSESTATE2)) {
        DIMOUSESTATE *m = data;
        s_mouse_seen = 1;
        int b = m->rgbButtons[0] & 0x80;
        InterlockedIncrement(&g_diag_mouse_reads);
        if (b && !s_mbtn) InterlockedIncrement(&g_diag_clicks);
        if (capturing()) {
            InterlockedExchangeAdd(&s_mdx, m->lX); InterlockedExchangeAdd(&s_mdy, m->lY);
            if (b && !s_mbtn) q_push(0x1000);
        } else if (b && !s_mbtn && ui_click()) s_eat_state = 1;
        if (!b) s_eat_state = 0;
        if (s_eat_state) m->rgbButtons[0] = 0;
        if (b && (s_eat_state || blocking()) && !(s_mbtn)) InterlockedIncrement(&g_diag_clicks_kept);
        s_mbtn = b;
        if (blocking()) memset(data, 0, cb);
    }
    return hr;
}

static HRESULT WINAPI hk_gdd(void *d, DWORD cb, DIDEVICEOBJECTDATA *od, DWORD *inout, DWORD fl)
{
    HRESULT hr = o_gdd[vt_index(d)](d, cb, od, inout, fl);
    if (FAILED(hr) || !od || !inout || (fl & DIGDD_PEEK)) return hr;
    int t = dev_type(d);
    DWORD n = *inout, w = 0;
    if (t == 1) InterlockedIncrement(&g_diag_mouse_reads); else if (t == 2) InterlockedIncrement(&g_diag_key_reads);
    BYTE *base = (BYTE *)od;
    for (DWORD i = 0; i < n; i++) {
        DIDEVICEOBJECTDATA *e = (DIDEVICEOBJECTDATA *)(base + (size_t)i * cb);
        int keep = !blocking();
        if (t == 2) {
            s_kbd_seen = 1;
            if (e->dwOfs == DIK_F12) { if (e->dwData & 0x80) q_push(DIK_F12); keep = 0; }
            else if (techtree_key_code(NULL) && e->dwOfs == (DWORD)techtree_key_code(NULL)) { if (e->dwData & 0x80) q_push((int)e->dwOfs); keep = 0; }
            else if (e->dwOfs == DIK_HOME && !capturing()) {
                static int eat;
                if (e->dwData & 0x80) { eat = mi_alert_key(); if (eat) keep = 0; }
                else if (eat) { keep = 0; eat = 0; }
            }
            else if (capturing() && (e->dwData & 0x80)) q_push((int)e->dwOfs);
        } else if (t == 1) {
            s_mouse_seen = 1;
            if (capturing()) {
                if (e->dwOfs == DIMOFS_X) InterlockedExchangeAdd(&s_mdx, (LONG)e->dwData);
                else if (e->dwOfs == DIMOFS_Y) InterlockedExchangeAdd(&s_mdy, (LONG)e->dwData);
                else if (e->dwOfs == DIMOFS_BUTTON0 && (e->dwData & 0x80)) q_push(0x1000);
            } else if (e->dwOfs == DIMOFS_BUTTON0) {          /* 3.2: the speed buttons in the unit panel */
                if ((e->dwData & 0x80) && ui_click()) { keep = 0; s_eat_up = 1; }
                else if (!(e->dwData & 0x80) && s_eat_up) { keep = 0; s_eat_up = 0; }
            }
        }
        if (t == 1 && e->dwOfs == DIMOFS_BUTTON0 && (e->dwData & 0x80)) {
            InterlockedIncrement(&g_diag_clicks);
            if (!keep) InterlockedIncrement(&g_diag_clicks_kept);
        }
        if (keep) {
            if (w != i) memcpy(base + (size_t)w * cb, e, cb);
            w++;
        }
    }
    *inout = w;
    return hr;
}

/* the window's messages: a quick key press can fall between two DirectInput polls at a low frame
   rate, the message queue keeps it. While the panel is open the game gets no key or mouse messages. */
static HHOOK s_msg_hook;
static LRESULT CALLBACK msg_hook(int code, WPARAM wp, LPARAM lp)
{
    if (code == HC_ACTION && wp == PM_REMOVE && lp) {
        MSG *m = (MSG *)lp;
        if (m->message == WM_LBUTTONDOWN) InterlockedIncrement(&g_diag_msg_clicks);
        if (m->message == WM_KEYDOWN || m->message == WM_SYSKEYDOWN || m->message == WM_KEYUP || m->message == WM_SYSKEYUP ||
            m->message == WM_CHAR) {
            int sc = (int)((m->lParam >> 16) & 0xff) | ((m->lParam >> 24) & 1 ? 0x80 : 0);
            int down = m->message == WM_KEYDOWN || m->message == WM_SYSKEYDOWN;
            int ttvk = 0, ttk = techtree_key_code(&ttvk);
            if (m->wParam == VK_F12 && m->message != WM_CHAR) { if (down && !(m->lParam & 0x40000000)) q_push(DIK_F12); m->message = WM_NULL; }
            else if (ttk && (int)m->wParam == ttvk && m->message != WM_CHAR) { if (down && !(m->lParam & 0x40000000)) q_push(ttk); m->message = WM_NULL; }
            else if (capturing() || ee_now() < s_block_until) {
                if (down && sc) q_push(sc);
                s_kbd_seen = 1;
                m->message = WM_NULL;
            }
        } else if (capturing() && m->message >= WM_MOUSEFIRST && m->message <= WM_MOUSELAST) {
            if (m->message == WM_LBUTTONDOWN) q_push(0x1000);
            m->message = WM_NULL;
        } else if (m->message == WM_LBUTTONDOWN && !s_eat_up && !s_eat_state && ui_click()) {
            m->message = WM_NULL;                             /* 3.2: a speed button (when the game reads clicks this way) */
        }
    }
    return CallNextHookEx(s_msg_hook, code, wp, lp);
}

static void patch_vt(void **vt, int k)
{
    if (!vt || vt == s_vt[0] || vt == s_vt[1]) return;
    DWORD old;
    if (!VirtualProtect(vt + 9, 2 * sizeof(void *), PAGE_EXECUTE_READWRITE, &old)) return;
    o_gds[k] = (gds_fn)vt[9]; o_gdd[k] = (gdd_fn)vt[10];
    vt[9] = (void *)hk_gds; vt[10] = (void *)hk_gdd;
    VirtualProtect(vt + 9, 2 * sizeof(void *), old, &old);
    s_vt[k] = vt;
}

static void hook_dinput(void)
{
    HMODULE m = LoadLibraryA("dinput.dll");
    typedef HRESULT (WINAPI *create_fn)(HINSTANCE, DWORD, IDirectInputA **, IUnknown *);
    create_fn create = m ? (create_fn)(void *)GetProcAddress(m, "DirectInputCreateA") : NULL;
    IDirectInputA *di = NULL;
    if (!create || FAILED(create(GetModuleHandleA(NULL), 0x0700, &di, NULL)) || !di) {
        ee_log("settings panel: DirectInput not found: the game keeps its input while the panel is open");
        return;
    }
    IDirectInputDeviceA *dev = NULL;
    if (SUCCEEDED(IDirectInput_CreateDevice(di, &GUID_SysKeyboard, &dev, NULL)) && dev) {
        patch_vt(*(void ***)dev, 0);
        IDirectInputDevice7A *d7 = NULL;
        if (SUCCEEDED(IDirectInputDevice_QueryInterface(dev, &IID_IDirectInputDevice7A, (void **)&d7)) && d7) {
            if (*(void ***)d7 != s_vt[0]) patch_vt(*(void ***)d7, 1);
            IDirectInputDevice7_Release(d7);
        }
        IDirectInputDevice_Release(dev);
    }
    IDirectInput_Release(di);
    ee_log("settings panel: F12 (input hooks %s%s)", s_vt[0] ? "ready" : "missing", s_vt[1] ? ", 2 tables" : "");
}

/* ------------------------------------------------------------------ settings file (edited as text) */
static char *ib;
static size_t in_, icap;
static void ini_load(const char *p)
{
    free(ib); ib = NULL; in_ = 0;
    FILE *f = fopen(p, "rb");
    long n = 0;
    if (f) { fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET); }
    icap = (size_t)(n > 0 ? n : 0) + 4096;
    ib = malloc(icap);
    if (f) { in_ = fread(ib, 1, (size_t)(n > 0 ? n : 0), f); fclose(f); }
}
static void ini_splice(size_t at, size_t cut, const char *ins)
{
    size_t k = strlen(ins);
    if (in_ - cut + k + 1 > icap) { icap = in_ - cut + k + 4096; ib = realloc(ib, icap); }
    memmove(ib + at + k, ib + at + cut, in_ - at - cut);
    memcpy(ib + at, ins, k);
    in_ = in_ - cut + k;
}
static void ini_set(const char *sec, const char *key, const char *v)
{
    const char *nl = "\r\n";
    size_t i = 0, sec_end = (size_t)-1;
    int in_sec = 0;
    while (i < in_) {
        size_t e = i;
        while (e < in_ && ib[e] != '\n') e++;
        size_t le = e;
        if (le > i && ib[le - 1] == '\r') le--;
        size_t s0 = i;
        while (s0 < le && (ib[s0] == ' ' || ib[s0] == '\t')) s0++;
        if (s0 < le && ib[s0] == '[') {
            if (in_sec) break;
            const char *c = memchr(ib + s0, ']', le - s0);
            in_sec = c && (size_t)(c - (ib + s0 + 1)) == strlen(sec) && !_strnicmp(ib + s0 + 1, sec, strlen(sec));
        } else if (in_sec && s0 < le && ib[s0] != ';' && ib[s0] != '#') {
            const char *eq = memchr(ib + s0, '=', le - s0);
            if (eq) {
                size_t kl = (size_t)(eq - (ib + s0));
                while (kl && (ib[s0 + kl - 1] == ' ' || ib[s0 + kl - 1] == '\t')) kl--;
                if (kl == strlen(key) && !_strnicmp(ib + s0, key, kl)) {
                    size_t vs = (size_t)(eq - ib) + 1;
                    ini_splice(vs, le - vs, v);
                    return;
                }
                sec_end = e < in_ ? e + 1 : e;
            }
        }
        i = e < in_ ? e + 1 : e;
    }
    char line[256];
    if (in_sec) {
        if (sec_end == (size_t)-1) sec_end = i;
        if (sec_end > 0 && sec_end == in_ && ib[in_ - 1] != '\n') ini_splice(in_, 0, nl), sec_end = in_;
        snprintf(line, sizeof line, "%s=%s%s", key, v, nl);
        ini_splice(sec_end, 0, line);
    } else {
        if (in_ && ib[in_ - 1] != '\n') ini_splice(in_, 0, nl);
        snprintf(line, sizeof line, "%s[%s]%s%s=%s%s", in_ ? nl : "", sec, nl, key, v, nl);
        ini_splice(in_, 0, line);
    }
}
static void ini_seti(const char *sec, const char *key, int v) { char b[16]; snprintf(b, sizeof b, "%d", v); ini_set(sec, key, b); }
static void ini_setf(const char *sec, const char *key, float v) { char b[32]; snprintf(b, sizeof b, "%.2f", v); ini_set(sec, key, b); }

static void save_settings(void)
{
    char p[MAX_PATH];
    snprintf(p, sizeof p, "%s\\ee2k_renderer.ini", g_dir);
    ini_load(p);
    if (s_sel[P_FPS] >= 0) ini_seti("Renderer", "FrameRateLimit", fps_vals[s_sel[P_FPS]]);
    ini_seti("Renderer", "FrameRateCounter", cfg.fps_counter);
    ini_set("Renderer", "VSync", cfg.vsync > 0 ? "on" : "off");
    ini_seti("Renderer", "AntiAliasing", cfg.msaa);
    ini_seti("Shadows", "Enabled", cfg.shadows);
    if (cfg.shadows) { ini_seti("Shadows", "MapSize", cfg.shadow_map); ini_seti("Shadows", "Soft", cfg.shadow_soft); }
    ini_seti("Lighting", "AmbientOcclusion", cfg.ao);
    ini_seti("World", "Enabled", cfg.post);
    ini_setf("World", "EpochColour", cfg.epoch_look);
    ini_setf("World", "Bloom", cfg.bloom);
    ini_setf("World", "Haze", cfg.haze);
    ini_seti("World", "PixelLighting", cfg.pixel_light);
    ini_seti("World", "Water", cfg.water);
    for (int k = 0; k < NCHIP; k++) ini_setf("World", chips[k].key, chip_get(k));
    static const char *wn[4] = { "off", "auto", "snow", "rain" };
    ini_set("World", "Weather", wn[s_sel[P_WEATHER] >= 0 ? s_sel[P_WEATHER] : 1]);
    if (s_sel[P_PRESET] >= 0) {
        s_preset_base = s_sel[P_PRESET];
        ini_seti("Textures", "Anisotropy", s_preset_base == 0 ? 4 : s_preset_base == 1 ? 8 : 16);   /* used from the next start */
    }
    if (s_preset_base >= 0) {
        char b[16];
        WideCharToMultiByte(CP_ACP, 0, preset_names[s_preset_base], -1, b, sizeof b, NULL, NULL);
        ini_set("Launcher", "Preset", b);
    }
    FILE *f = fopen(p, "wb");
    if (f) { fwrite(ib, 1, in_, f); fclose(f); ee_log("settings panel: settings saved"); }
    else ee_log("settings panel: could not save %s", p);
}

/* ------------------------------------------------------------------ state <-> cfg */
static void detect_preset(void)
{
    s_sel[P_PRESET] = -1;
    for (int p = 0; p < 4; p++) {
        int ok = 1;
        for (int k = 0; k < 6; k++) if (s_sel[P_AA + k] != presets[p][k]) ok = 0;
        for (int k = 0; k < NCHIP; k++) if (s_chip[k] != (p > 0)) ok = 0;
        if (ok) { s_sel[P_PRESET] = p; return; }
    }
}

static void sync_from_cfg(void)
{
    s_sel[P_FPS] = -1;
    for (int i = 0; i < 6; i++) if (fps_vals[i] == cfg.fps_limit) s_sel[P_FPS] = i;
    s_sel[P_COUNTER] = cfg.fps_counter ? 1 : 0;
    if (cfg.vsync >= 0) s_sel[P_VSYNC] = cfg.vsync;
    else {
        HKEY k;
        DWORD v = 0, n = sizeof v;
        if (!RegOpenKeyExA(HKEY_CURRENT_USER, ee_regkey(), 0, KEY_READ, &k)) {
            RegQueryValueExA(k, "Wait for VSync", NULL, NULL, (BYTE *)&v, &n);
            RegCloseKey(k);
        }
        s_sel[P_VSYNC] = v ? 1 : 0;
    }
    s_sel[P_AA] = cfg.msaa >= 8 ? 3 : cfg.msaa >= 4 ? 2 : cfg.msaa >= 2 ? 1 : 0;
    s_sel[P_SHADOWS] = !cfg.shadows ? 0 : cfg.shadow_map >= 4096 ? 2 : 1;
    s_sel[P_AO] = cfg.ao ? 1 : 0;
    s_sel[P_WORLD] = cfg.post && (cfg.epoch_look > 0.01f || cfg.pixel_light) ? 1 : 0;
    s_sel[P_WATER] = cfg.post && cfg.water ? 1 : 0;
    s_sel[P_WEATHER] = !cfg.post ? 0 : cfg.weather < 0 ? 1 : cfg.weather == 0 ? 0 : cfg.weather == 1 ? 2 : 3;
    if (cfg.epoch_look > 0.01f) s_epoch = cfg.epoch_look;
    if (cfg.bloom > 0.001f) s_bloom = cfg.bloom;
    if (cfg.haze > 0.001f) s_haze = cfg.haze;
    for (int k = 0; k < NCHIP; k++) {
        float v = chip_get(k);
        s_chip[k] = cfg.post && v > 0.001f;
        if (v > 0.001f) s_chip_k[k] = v;
    }
    detect_preset();
    if (s_preset_base < 0) {
        char ini[MAX_PATH], b[16];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        GetPrivateProfileStringA("Launcher", "Preset", "", b, sizeof b, ini);
        for (int p = 0; p < 4; p++) { char n[16]; WideCharToMultiByte(CP_ACP, 0, preset_names[p], -1, n, 16, NULL, NULL); if (!_stricmp(b, n)) s_preset_base = p; }
    }
    if (s_sel[P_PRESET] >= 0) s_preset_base = s_sel[P_PRESET];
}

/* the rows' choices into cfg; targets that change size or format are made again before the next frame */
static void apply_to_cfg(void)
{
    static const int aa[4] = { 0, 2, 4, 8 };
    int old_msaa = cfg.msaa, old_sh = cfg.shadows, old_ao = cfg.ao, old_post = cfg.post, old_water = cfg.water;
    if (s_sel[P_FPS] >= 0) cfg.fps_limit = fps_vals[s_sel[P_FPS]];
    cfg.fps_counter = s_sel[P_COUNTER];
    cfg.vsync = s_sel[P_VSYNC];
    cfg.msaa = aa[s_sel[P_AA]];
    cfg.shadows = s_sel[P_SHADOWS] > 0;
    if (cfg.shadows) { cfg.shadow_map = s_sel[P_SHADOWS] == 2 ? 4096 : 2048; cfg.shadow_soft = s_sel[P_SHADOWS] == 2 ? 2 : 1; }
    cfg.ao = s_sel[P_AO];
    int wl = s_sel[P_WORLD], wa = s_sel[P_WATER], we = s_sel[P_WEATHER];
    cfg.epoch_look = wl ? s_epoch : 0; cfg.bloom = wl ? s_bloom : 0; cfg.haze = wl ? s_haze : 0; cfg.pixel_light = wl;
    cfg.water = wa;
    cfg.weather = we == 0 ? 0 : we == 1 ? -1 : we == 2 ? 1 : 2;
    int any = 0;
    for (int k = 0; k < NCHIP; k++) { chip_put(k, s_chip[k] ? s_chip_k[k] : 0); any |= s_chip[k]; }
    cfg.post = wl || wa || we || any;
    if (cfg.msaa != old_msaa || cfg.shadows != old_sh || cfg.ao != old_ao || cfg.post != old_post || cfg.water != old_water)
        s_rebuild = 1;
    s_changed = 1;
}

static void choose(int r, int o)
{
    if (r == P_CHIPS) {
        if (o < 0 || o >= NCHIP) return;
        s_chip[o] ^= 1;
        detect_preset();
        apply_to_cfg();
        return;
    }
    if (r < 0 || r >= P_ROWS || o < 0 || o >= rows[r].n) return;
    s_sel[r] = o;
    if (r == P_PRESET) {
        for (int k = 0; k < 6; k++) s_sel[P_AA + k] = presets[o][k];
        for (int k = 0; k < NCHIP; k++) s_chip[k] = o > 0;
        s_preset_base = o;
    }
    else if (r >= P_AA) detect_preset();
    apply_to_cfg();
}

/* called before the frame is shown, after the 3D view is finished (multisampling resolved) */
void panel_apply_pending(void)
{
    if (!s_rebuild || msaa_active() || !G.rt) return;
    s_rebuild = 0;
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 0, NULL, NULL);
    msaa_set_mode(G.rt_w, G.rt_h);
    shadow_set_mode(G.rt_w, G.rt_h);
    post_release();
    device_invalidate_rt();
    ee_log("settings panel: anti-aliasing %d, shadows %d (map %d), ambient occlusion %d, world look %d, water %d",
           cfg.msaa, cfg.shadows, cfg.shadow_map, cfg.ao, cfg.post, cfg.water);
}

/* ------------------------------------------------------------------ layout (logical pixels at 1440p) */
#define PW 960
#define PH 824
#define ROW0 104
#define ROWH 50
#define PILLX 345
static float s_k = 1;                   /* window pixels per logical pixel */
static int s_px, s_py;                  /* the panel's top-left corner in window pixels */

static void pill_rect(int r, int i, float *x, float *y, float *w, float *h)
{
    float gap = 8, total = PW - 40 - PILLX;
    *w = (total - gap * (rows[r].n - 1)) / rows[r].n;
    *x = PILLX + i * (*w + gap); *y = ROW0 + r * ROWH + 7; *h = 36;
}
#define CHIPY (ROW0 + P_ROWS * ROWH + 40)      /* the switches, under their heading */
static void chip_rect(int k, float *x, float *y, float *w, float *h)
{
    float gap = 8;
    *w = (PW - 80 - gap * (NCHIP - 1)) / NCHIP;
    *x = 40 + k * (*w + gap); *y = CHIPY; *h = 38;
}
#define DONE_X (PW - 40 - 170)
#define DONE_Y (PH - 76)
#define DONE_W 170
#define DONE_H 46

static void hit(float wx, float wy, int *row, int *opt, int *done)
{
    float x = (wx - s_px) / s_k, y = (wy - s_py) / s_k;
    *row = *opt = -1; *done = 0;
    if (x >= DONE_X && x < DONE_X + DONE_W && y >= DONE_Y && y < DONE_Y + DONE_H) { *done = 1; return; }
    for (int k = 0; k < NCHIP; k++) {
        float cx, cy, cw, ch;
        chip_rect(k, &cx, &cy, &cw, &ch);
        if (x >= cx && x < cx + cw && y >= cy - 4 && y < cy + ch + 4) { *row = P_CHIPS; *opt = k; return; }
    }
    for (int r = 0; r < P_ROWS; r++) {
        if (y < ROW0 + r * ROWH || y >= ROW0 + (r + 1) * ROWH || x < 24 || x >= PW - 24) continue;
        *row = r;
        for (int i = 0; i < rows[r].n; i++) {
            float px, py, pw, ph;
            pill_rect(r, i, &px, &py, &pw, &ph);
            if (x >= px - 4 && x < px + pw + 4 && y >= py - 6 && y < py + ph + 6) *opt = i;
        }
    }
}

/* ------------------------------------------------------------------ drawing (GDI at 2x, then reduced) */
#define KEY 0x00ff00ffu
static ID3D11Texture2D *s_tex, *s_cur_tex;
static ID3D11ShaderResourceView *s_srv, *s_cur_srv;
static int s_tw, s_th, s_cw, s_ch;
static unsigned s_drawn_hash = 1;

static HFONT mkfont(float px, int bold) { return CreateFontW(-(int)(px + 0.5f), 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI"); }
static void rrect(HDC dc, float s, float x, float y, float w, float h, float r, COLORREF fill, COLORREF line, int lw)
{
    HPEN pen = line == (COLORREF)-1 ? (HPEN)GetStockObject(NULL_PEN) : CreatePen(PS_INSIDEFRAME, lw, line);
    HBRUSH br = fill == (COLORREF)-1 ? (HBRUSH)GetStockObject(NULL_BRUSH) : CreateSolidBrush(fill);
    HGDIOBJ op = SelectObject(dc, pen), ob = SelectObject(dc, br);
    RoundRect(dc, (int)(x * s), (int)(y * s), (int)((x + w) * s) + 1, (int)((y + h) * s) + 1, (int)(r * 2 * s), (int)(r * 2 * s));
    SelectObject(dc, op); SelectObject(dc, ob);
    if (line != (COLORREF)-1) DeleteObject(pen);
    if (fill != (COLORREF)-1) DeleteObject(br);
}
static void txt(HDC dc, float s, HFONT f, COLORREF c, float x, float y, float w, float h, UINT fmt, const wchar_t *t)
{
    RECT r = { (LONG)(x * s), (LONG)(y * s), (LONG)((x + w) * s), (LONG)((y + h) * s) };
    SelectObject(dc, f);
    SetTextColor(dc, c);
    DrawTextW(dc, t, -1, &r, fmt | DT_NOPREFIX);
}
#define C(rgb) RGB((rgb) >> 16 & 255, (rgb) >> 8 & 255, (rgb) & 255)

/* reduce a 2x picture drawn on the key colour to straight-alpha BGRA */
static void reduce(const DWORD *src, int sw, DWORD *dst, int w, int h, int alpha_inside)
{
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int r = 0, g = 0, b = 0, n = 0;
            for (int j = 0; j < 2; j++)
                for (int i = 0; i < 2; i++) {
                    DWORD c = src[(y * 2 + j) * sw + x * 2 + i] & 0xffffff;
                    if (c == KEY) continue;
                    r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255; n++;
                }
            if (!n) { dst[y * w + x] = 0; continue; }
            int a = n * alpha_inside / 4;
            dst[y * w + x] = (DWORD)a << 24 | (DWORD)(r / n) << 16 | (DWORD)(g / n) << 8 | (DWORD)(b / n);
        }
}

static int upload(ID3D11Texture2D **tex, ID3D11ShaderResourceView **srv, int *tw, int *th, int w, int h, const DWORD *px)
{
    if (!*tex || *tw != w || *th != h) {
        SAFE_RELEASE(*srv); SAFE_RELEASE(*tex);
        D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, tex))) return 0;
        ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)*tex, NULL, srv);
        *tw = w; *th = h;
    }
    ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)*tex, 0, NULL, px, (UINT)w * 4, 0);
    return 1;
}

static void render_panel(void)
{
    int w = (int)(PW * s_k + 0.5f), h = (int)(PH * s_k + 0.5f);
    float s = s_k * 2;                                   /* drawn at twice the size */
    int W2 = w * 2, H2 = h * 2;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W2; bi.bmiHeader.biHeight = -H2;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bm) { DeleteDC(dc); return; }
    HGDIOBJ obm = SelectObject(dc, bm);
    DWORD *px = bits;
    for (int i = 0; i < W2 * H2; i++) px[i] = KEY;
    SetBkMode(dc, TRANSPARENT);
    HFONT f_title = mkfont(30 * s, 1), f_sub = mkfont(15 * s, 0), f_lab = mkfont(18 * s, 0), f_pill = mkfont(16.5f * s, 0),
          f_pillb = mkfont(16.5f * s, 1), f_hint = mkfont(15.5f * s, 0), f_btn = mkfont(19 * s, 1);
    HGDIOBJ of = SelectObject(dc, f_lab);
    /* the plate */
    rrect(dc, s, 0, 0, PW, PH, 18, C(0x0a1424), C(0x2f5a78), (int)(2 * s));
    for (int i = 0; i < 4; i++) {                        /* the timeline line under the title: gold to cyan */
        COLORREF c[4] = { C(0xf0c16a), C(0xc9c48a), C(0x8fc8b8), C(0x5dc8d2) };
        rrect(dc, s, 40 + i * (PW - 80) / 4.0f, 84, (PW - 80) / 4.0f + 1, 2, 0, c[i], (COLORREF)-1, 0);
    }
    txt(dc, s, f_title, C(0xf0c16a), 40, 22, 400, 44, DT_LEFT | DT_SINGLELINE | DT_VCENTER, L"RE-VISION");
    txt(dc, s, f_sub, C(0x5dc8d2), 236, 22, 300, 44, DT_LEFT | DT_SINGLELINE | DT_VCENTER, L"SETTINGS");
    txt(dc, s, f_sub, C(0x7d8ea6), PW - 440, 22, 400, 44, DT_RIGHT | DT_SINGLELINE | DT_VCENTER, L"F12 or Esc closes  \x00b7  arrow keys work too");
    for (int r = 0; r < P_ROWS; r++) {
        float y = ROW0 + r * ROWH;
        int hov = s_hover_row == r, foc = s_focus == r;
        if (foc) rrect(dc, s, 24, y + 4, 4, ROWH - 8, 2, C(0x5dc8d2), (COLORREF)-1, 0);
        wchar_t lab[96];
        if (r == P_PRESET && s_sel[r] < 0)
            _snwprintf(lab, 96, s_preset_base >= 0 ? L"%s \x2014 %s, changed" : L"%s \x2014 custom", rows[r].label,
                       s_preset_base >= 0 ? preset_names[s_preset_base] : L"");
        else if (r == P_FPS && s_sel[r] < 0) _snwprintf(lab, 96, L"%s \x2014 %d", rows[r].label, cfg.fps_limit);
        else _snwprintf(lab, 96, L"%s", rows[r].label);
        txt(dc, s, f_lab, (hov || foc) ? C(0xffffff) : C(0xd5deea), 40, y, PILLX - 48, ROWH, DT_LEFT | DT_SINGLELINE | DT_VCENTER, lab);
        for (int i = 0; i < rows[r].n; i++) {
            float x, yy, ww, hh;
            pill_rect(r, i, &x, &yy, &ww, &hh);
            int sel = s_sel[r] == i, ph = hov && s_hover_opt == i;
            rrect(dc, s, x, yy, ww, hh, 8, sel ? C(0x1c4a6e) : ph ? C(0x13263f) : C(0x0c1729),
                  sel ? C(0x5dc8d2) : ph ? C(0x4a9aa6) : C(0x2a4560), (int)((sel ? 2 : 1) * s));
            txt(dc, s, sel ? f_pillb : f_pill, sel ? C(0xffffff) : ph ? C(0xe6f4ff) : C(0xa9b8cc), x, yy, ww, hh,
                DT_CENTER | DT_SINGLELINE | DT_VCENTER, rows[r].opt[i]);
        }
    }
    /* 3.3: the living world */
    {
        float y = ROW0 + P_ROWS * ROWH;
        int foc = s_focus == P_CHIPS;
        if (foc) rrect(dc, s, 24, y + 8, 4, 76, 2, C(0x5dc8d2), (COLORREF)-1, 0);
        rrect(dc, s, 40, y + 14, PW - 80, 1, 0, C(0x22384f), (COLORREF)-1, 0);
        txt(dc, s, f_sub, C(0x5dc8d2), 40, y + 16, 400, 22, DT_LEFT | DT_SINGLELINE | DT_VCENTER, L"LIVING WORLD");
        for (int k = 0; k < NCHIP; k++) {
            float x, yy, ww, hh;
            chip_rect(k, &x, &yy, &ww, &hh);
            int on = s_chip[k], ph = (s_hover_row == P_CHIPS && s_hover_opt == k) || (foc && s_chip_foc == k && s_hover_row < 0);
            rrect(dc, s, x, yy, ww, hh, 8, on ? C(0x1c4a6e) : ph ? C(0x13263f) : C(0x0c1729),
                  on ? C(0x5dc8d2) : ph ? C(0x4a9aa6) : C(0x2a4560), (int)((on ? 2 : 1) * s));
            rrect(dc, s, x + ww - 12, yy + 6, 6, 6, 3, on ? C(0x7cf0a0) : C(0x3a4a5c), (COLORREF)-1, 0);   /* on / off lamp */
            txt(dc, s, f_pill, on ? C(0xffffff) : ph ? C(0xe6f4ff) : C(0x8a9ab0), x, yy, ww, hh,
                DT_CENTER | DT_SINGLELINE | DT_VCENTER, chips[k].label);
        }
    }
    /* help and the Done button */
    int hr = s_hover_row >= 0 ? s_hover_row : s_focus;
    wchar_t chint[256];
    if (hr == P_CHIPS) {
        int k = s_hover_row == P_CHIPS && s_hover_opt >= 0 ? s_hover_opt : s_chip_foc;
        _snwprintf(chint, 256, L"%s  %s", chips[k].hint, s_chip[k] ? L"(On: click to turn off.)" : L"(Off: click to turn on.)");
    }
    const wchar_t *hint = s_hover_done ? L"Saves these settings in ee2k_renderer.ini and goes back to the game."
                                       : hr == P_CHIPS ? chint : rows[hr].hint;
    rrect(dc, s, 24, PH - 92, DONE_X - 40, 78, 10, C(0x0e1c30), C(0x22384f), (int)s);
    txt(dc, s, f_hint, C(0xb8c7dc), 38, PH - 84, DONE_X - 68, 64, DT_LEFT | DT_WORDBREAK, hint);
    rrect(dc, s, DONE_X, DONE_Y, DONE_W, DONE_H, 11, s_hover_done ? C(0x24597f) : C(0x1c4a6e), C(0xf0c16a), (int)(2 * s));
    txt(dc, s, f_btn, C(0xffffff), DONE_X, DONE_Y, DONE_W, DONE_H, DT_CENTER | DT_SINGLELINE | DT_VCENTER, L"Done");
    GdiFlush();
    SelectObject(dc, of);
    HFONT fs[] = { f_title, f_sub, f_lab, f_pill, f_pillb, f_hint, f_btn };
    for (size_t i = 0; i < sizeof fs / sizeof fs[0]; i++) DeleteObject(fs[i]);
    DWORD *out = malloc((size_t)w * h * 4);
    if (out) {
        reduce(px, W2, out, w, h, 255);
        upload(&s_tex, &s_srv, &s_tw, &s_th, w, h, out);
        free(out);
    }
    SelectObject(dc, obm); DeleteObject(bm); DeleteDC(dc);
}

static void render_cursor(void)
{
    int w = (int)(26 * s_k) + 2, h = (int)(36 * s_k) + 2;
    float s = s_k * 2;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w * 2; bi.bmiHeader.biHeight = -h * 2;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bm) { DeleteDC(dc); return; }
    HGDIOBJ obm = SelectObject(dc, bm);
    DWORD *px = bits;
    for (int i = 0; i < w * h * 4; i++) px[i] = KEY;
    static const float pts[7][2] = { { 1, 1 }, { 1, 27 }, { 7.5f, 21 }, { 12, 31 }, { 16.5f, 29 }, { 12.2f, 19.5f }, { 21, 19.5f } };
    POINT p[7];
    for (int i = 0; i < 7; i++) { p[i].x = (LONG)(pts[i][0] * s); p[i].y = (LONG)(pts[i][1] * s); }
    HPEN pen = CreatePen(PS_SOLID, (int)(2 * s), RGB(10, 20, 36));
    HBRUSH br = CreateSolidBrush(RGB(240, 248, 255));
    HGDIOBJ op = SelectObject(dc, pen), ob = SelectObject(dc, br);
    Polygon(dc, p, 7);
    SelectObject(dc, op); SelectObject(dc, ob); DeleteObject(pen); DeleteObject(br);
    GdiFlush();
    DWORD *out = malloc((size_t)w * h * 4);
    if (out) { reduce(px, w * 2, out, w, h, 255); upload(&s_cur_tex, &s_cur_srv, &s_cw, &s_ch, w, h, out); free(out); }
    SelectObject(dc, obm); DeleteObject(bm); DeleteDC(dc);
}

void panel_release(void)
{
    SAFE_RELEASE(s_srv); SAFE_RELEASE(s_tex); SAFE_RELEASE(s_cur_srv); SAFE_RELEASE(s_cur_tex);
    s_tw = s_th = s_cw = s_ch = 0;
    s_drawn_hash = 1;
}

/* ------------------------------------------------------------------ open / close and input */
static double s_last_toggle;

static void open_panel(void)
{
    sync_from_cfg();
    s_changed = 0;
    s_hover_row = s_hover_opt = -1; s_hover_done = 0;
    s_cx = G.sc_w * 0.5f; s_cy = G.sc_h * 0.5f;
    if (g_panel_hwnd) {
        POINT c;
        if (GetCursorPos(&c) && ScreenToClient(g_panel_hwnd, &c)) s_last_sys = c;
    }
    s_mdx = s_mdy = 0;
    s_qt = s_qh;
    s_open = 1;
    ee_log("settings panel: open");
}

static void close_panel(void)
{
    s_open = 0;
    s_block_until = ee_now() + 300.0;
    if (s_changed) save_settings();
    s_changed = 0;
    ee_log("settings panel: closed");
}

static void toggle(void)
{
    double now = ee_now();
    if (now - s_last_toggle < 250.0) return;    /* the same press seen by two input paths */
    s_last_toggle = now;
    if (s_open) close_panel(); else open_panel();
}

static void key(int sc)
{
    switch (sc) {
    case DIK_F12: toggle(); break;
    case DIK_ESCAPE: if (s_open) toggle(); break;
    case DIK_UP: s_focus = (s_focus + P_ROWS) % (P_ROWS + 1); break;
    case DIK_DOWN: case DIK_TAB: s_focus = (s_focus + 1) % (P_ROWS + 1); break;
    case DIK_LEFT:
        if (s_focus == P_CHIPS) s_chip_foc = (s_chip_foc + NCHIP - 1) % NCHIP;
        else choose(s_focus, (s_sel[s_focus] < 0 ? 1 : s_sel[s_focus]) - 1);
        break;
    case DIK_RIGHT:
        if (s_focus == P_CHIPS) s_chip_foc = (s_chip_foc + 1) % NCHIP;
        else choose(s_focus, s_sel[s_focus] + 1);
        break;
    case DIK_SPACE: if (s_focus == P_CHIPS) choose(P_CHIPS, s_chip_foc); break;
    case DIK_RETURN: case DIK_NUMPADENTER: if (s_open) toggle(); break;
    }
}

/* fallback when DirectInput was not seen: the Windows keys and cursor */
static int async_edge(int vk, int *state)
{
    int d = (GetAsyncKeyState(vk) & 0x8000) != 0;
    int e = d && !*state;
    *state = d;
    return e;
}

static double s_last_click;

void panel_poll(void)
{
    static int inited, st_f12, st_esc, st_up, st_down, st_left, st_right, st_ret, st_lb;
    if (!inited) {
        inited = 1;
        InitializeCriticalSection(&s_qcs);
        s_qcs_ok = 1;
        hook_dinput();
    }
    if (!s_msg_hook && g_panel_hwnd) {
        DWORD tid = GetWindowThreadProcessId(g_panel_hwnd, NULL);
        s_msg_hook = SetWindowsHookExA(WH_GETMESSAGE, msg_hook, NULL, tid);
        ee_log("settings panel: window message hook %s", s_msg_hook ? "ready" : "failed");
    }
    /* keys */
    int v;
    while ((v = q_pop()) >= 0) {
        if (v == 0x1000) {
            if (s_open && ee_now() - s_last_click > 120.0) {
                s_last_click = ee_now();
                int r, o, d;
                hit(s_cx, s_cy, &r, &o, &d);
                if (d) toggle();
                else if (r >= 0) { s_focus = r; if (o >= 0) choose(r, o); }
            } else if (!s_open && techtree_capture() && ee_now() - s_last_click > 120.0) {
                s_last_click = ee_now();
                techtree_click(s_cx, s_cy);
            } else if (!s_open && graphs_capture() && ee_now() - s_last_click > 120.0) {
                s_last_click = ee_now();
                graphs_click(s_cx, s_cy);
            }
        } else if (!s_open && !graphs_capture() && v == techtree_key_code(NULL) && v) techtree_toggle();
        else if (!s_open && techtree_capture() && v != DIK_F12) techtree_key(v);
        else if (!s_open && graphs_capture() && v != DIK_F12) graphs_key(v);
        else key(v);
    }
    if (GetForegroundWindow() == g_panel_hwnd || !g_panel_hwnd) {
        if (async_edge(VK_F12, &st_f12)) toggle();
        { static int st_tt; int vk = 0; if (techtree_key_code(&vk) && !s_kbd_seen && async_edge(vk, &st_tt) && !s_open) techtree_toggle(); }
        if (s_open && !s_kbd_seen) {
            if (async_edge(VK_ESCAPE, &st_esc)) key(DIK_ESCAPE);
            if (async_edge(VK_UP, &st_up)) key(DIK_UP);
            if (async_edge(VK_DOWN, &st_down)) key(DIK_DOWN);
            if (async_edge(VK_LEFT, &st_left)) key(DIK_LEFT);
            if (async_edge(VK_RIGHT, &st_right)) key(DIK_RIGHT);
            if (async_edge(VK_RETURN, &st_ret)) key(DIK_RETURN);
        }
    }
    /* the match report opens and closes by itself: its cursor starts where the game's cursor is, and the game
       gets no input for a moment after it closes (the click on Continue stays out of the game) */
    static int was_cap;
    int cap = capturing();
    if (cap && !was_cap && !s_open) {
        extern RECT g_game_dst;
        if (G.rt_w && g_game_dst.right > g_game_dst.left) {
            s_cx = g_game_dst.left + g_cursor_x * (float)(g_game_dst.right - g_game_dst.left) / G.rt_w;
            s_cy = g_game_dst.top + g_cursor_y * (float)(g_game_dst.bottom - g_game_dst.top) / G.rt_h;
        }
        if (g_panel_hwnd) { POINT c; if (GetCursorPos(&c) && ScreenToClient(g_panel_hwnd, &c)) s_last_sys = c; }
        s_mdx = s_mdy = 0;
    }
    if (!cap && was_cap) s_block_until = ee_now() + 300.0;
    was_cap = cap;
    if (!cap) return;
    /* the cursor: the Windows cursor when it moves, otherwise the DirectInput movement */
    LONG dx = InterlockedExchange(&s_mdx, 0), dy = InterlockedExchange(&s_mdy, 0);
    POINT c;
    int sys_moved = 0;
    if (g_panel_hwnd && GetCursorPos(&c) && ScreenToClient(g_panel_hwnd, &c)) {
        if (c.x != s_last_sys.x || c.y != s_last_sys.y) { sys_moved = 1; s_cx = (float)c.x; s_cy = (float)c.y; }
        s_last_sys = c;
    }
    if (!sys_moved) {
        float sp = G.sc_h / 1440.0f * 1.25f;
        if (sp < 1) sp = 1;
        s_cx += dx * sp; s_cy += dy * sp;
    }
    if (s_cx < 0) s_cx = 0;
    if (s_cy < 0) s_cy = 0;
    if (s_cx > G.sc_w - 1) s_cx = (float)(G.sc_w - 1);
    if (s_cy > G.sc_h - 1) s_cy = (float)(G.sc_h - 1);
    if (!s_mouse_seen && async_edge(VK_LBUTTON, &st_lb)) q_push(0x1000);
}

int panel_is_open(void) { return s_open; }

void panel_draw(int W, int H)
{
    graphs_draw(W, H, s_cx, s_cy);         /* 3.5: the match report (only over the game's statistics) */
    techtree_draw(W, H);                   /* 3.9 */
    if (!s_open) {
        if (graphs_capture() || techtree_capture()) {
            if (!s_cur_tex) render_cursor();
            if (s_cur_srv) {
                int x = (int)s_cx, y = (int)s_cy;
                RECT dst = { x - 1, y - 1, x - 1 + s_cw, y - 1 + s_ch };
                quad_draw(s_cur_srv, &dst, NULL, s_cw, s_ch, 4, W, H, NULL);
            }
        }
        return;
    }
    float k = H / 1440.0f;
    if (k < 0.55f) k = 0.55f;
    if (PH * k > H - 20) k = (H - 20) / (float)PH;
    if (k != s_k) { s_k = k; panel_release(); }
    s_px = (W - (int)(PW * k + 0.5f)) / 2; s_py = (H - (int)(PH * k + 0.5f)) / 2;
    int r, o, d;
    hit(s_cx, s_cy, &r, &o, &d);
    s_hover_row = r; s_hover_opt = o; s_hover_done = d;
    unsigned hsh = 2166136261u;
#define MIX(v) hsh = (hsh ^ (unsigned)(v)) * 16777619u
    for (int i = 0; i < P_ROWS; i++) MIX(s_sel[i] + 7);
    for (int i = 0; i < NCHIP; i++) MIX(s_chip[i] + 11);
    MIX(s_chip_foc);
    MIX(r + 3); MIX(o + 3); MIX(d); MIX(s_focus); MIX(s_preset_base + 5); MIX(cfg.fps_limit); MIX(W); MIX(H);
    if (!s_tex || hsh != s_drawn_hash) { render_panel(); s_drawn_hash = hsh; }
    if (!s_cur_tex) render_cursor();
    float dim[4] = { 0.0f, 0.02f, 0.06f, 0.45f };       /* the game, darkened behind the panel */
    RECT all = { 0, 0, W, H };
    quad_draw(NULL, &all, NULL, 1, 1, 4, W, H, dim);
    if (s_srv) {
        RECT dst = { s_px, s_py, s_px + s_tw, s_py + s_th };
        quad_draw(s_srv, &dst, NULL, s_tw, s_th, 4, W, H, NULL);
    }
    if (s_cur_srv) {
        int x = (int)s_cx, y = (int)s_cy;
        RECT dst = { x - 1, y - 1, x - 1 + s_cw, y - 1 + s_ch };
        quad_draw(s_cur_srv, &dst, NULL, s_cw, s_ch, 4, W, H, NULL);
    }
}
