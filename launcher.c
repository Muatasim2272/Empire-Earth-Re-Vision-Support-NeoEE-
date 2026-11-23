/*
 * Empire Earth Re-Vision - launcher. Opens before the game: HUD size, frame rate, graphics and
 * renderer, then starts "Empire Earth.exe". Lives next to Empire Earth.exe (the installer puts it
 * there and makes the "Empire Earth Re-Vision" shortcuts point at it).
 * When the game is started directly (GOG Galaxy, the game's own shortcut), the Re-Vision Renderer
 * opens the launcher with --from-game before the game loads; Play then lets that game go on (exit
 * code 0) and Exit closes it (exit code 2).
 *
 * Everything it changes:
 *   ee2k_renderer.ini            the Re-Vision Renderer's settings (keys are edited in place, comments stay)
 *   Data\db\dbui*.dat            the HUD size (copied from EE2K\hud\<size>\), as "Change HUD size.bat"
 *   EE2K-backup\hudsize.txt      the HUD size chosen (read by the installer on upgrades)
 *   Data\Textures\ee2k_civbuilder_back_*.sst   dark or light Civilization Builder lists (EE2K\civ\)
 *   HKCU\Software\SSSI\Empire Earth  "Rasterizer Name" = "Re-Vision Renderer"
 *   Language.dll                 "Age" instead of "Epoch" in the game's text (3.4; the original is kept
 *                                as EE2K-backup\Language.dll.original)
 *   Data\WONLobby Resources\*.cfg  the same in the multiplayer room's texts (originals in EE2K-backup\lobby)
 *
 * Drawn by hand at twice the window's size and reduced with HALFTONE (smooth edges with plain GDI).
 */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <olectl.h>
#include <ocidl.h>
#include <stdio.h>
#include <wchar.h>
#include <math.h>
#include <stdlib.h>
#include <wctype.h>
#include <ctype.h>
#include <stdarg.h>
#include <shlobj.h>

#define VERSION L"LAUNCHER   \x00b7   3.10.0"
#define APP L"Empire Earth Re-Vision"
#define REN_NAME L"Re-Vision Renderer"
#define LW 980                  /* logical window size */
#define TOPB 66                 /* 3.9.9: the game picker under the header */
#define LH (916 + TOPB)          /* 3.6: +60 for the Display row */
#define SS 2                    /* supersampling */

enum { IDR_BG = 101, IDR_FTITLE, IDR_FUI, IDR_FUIB, IDI_APP = 1 };

/* ------------------------------------------------------------------ settings rows */
enum { R_SCREEN, R_HUD, R_FPS, R_VSYNC, R_COUNTER, R_RENDERER, R_START, R_DISPLAY, R_PRESET, R_AA, R_SHADOWS, R_AO, R_WORLD, R_WATER, R_WEATHER, R_ENGINEER, NROWS };
typedef struct {
    const wchar_t *label, *hint;
    int n;
    const wchar_t *opt[6];
    int sel, initial;
    int disabled_mask;
    int col, line;              /* column 0/1, line in the column */
} Row;
static Row rows[NROWS] = {
    { L"Screen size", L"",
      4, { L"1920\x00d7" L"1080", L"2560\x00d7" L"1440", L"3440\x00d7" L"1440", L"3840\x00d7" L"2160" }, 1, 1, 0, 0, 0 },
    { L"HUD size", L"Size of the in-game HUD (panels, icons, counters and their text). The menus' text grows half as much.",
      3, { L"100%", L"115%", L"130%" }, 0, 0, 0, 0, 1 },
    { L"Frame rate limit", L"", 6, { L"60", L"120", L"144", L"165", L"240", L"No limit" }, 5, 5, 0, 0, 2 },
    { L"Vertical sync", L"Waits for each refresh of the monitor: no tearing, and the frame rate never goes above the monitor's.",
      2, { L"Off", L"On" }, 0, 0, 0, 0, 3 },
    { L"Frame rate counter", L"Shows the frame rate in the top-left corner of the screen while you play.",
      2, { L"Off", L"On" }, 0, 0, 0, 0, 4 },
    { L"Renderer", L"DirectX 11 is the Re-Vision Renderer with all of its effects (recommended). dgVoodoo is the older path for PCs where "
      L"DirectX 11 gives trouble: no shadows, water, weather or epoch colours there.",
      2, { L"DirectX 11", L"dgVoodoo (classic)" }, 0, 0, 0, 0, 5 },
    { L"Open the launcher when the game starts", L"On: starting \"Empire Earth.exe\" directly (GOG Galaxy, the game's own "
      L"shortcut) opens this launcher first. Off: only the Re-Vision shortcut opens it; the game then starts with the last settings.",
      2, { L"Off", L"On" }, 1, 1, 0, 0, 6 },
    { L"Display", L"Full screen: the game covers the whole screen. Window: the game in a window with a title bar, so the "
      L"desktop and a second monitor stay free and Alt+Tab is instant. Size: WindowSize in the settings file.",
      2, { L"Full screen", L"Window" }, 0, 0, 0, 0, 7 },
    { L"Quality preset", L"Low for older PCs, Medium without the costly extras, High is the normal Re-Vision look, Ultra adds 8x "
      L"anti-aliasing and sharper shadows.", 4, { L"Low", L"Medium", L"High", L"Ultra" }, 2, 2, 0, 1, 0 },
    { L"Anti-aliasing", L"Smooths the stair-stepped edges of units, buildings, walls and trees.",
      4, { L"Off", L"2x", L"4x", L"8x" }, 2, 2, 0, 1, 1 },
    { L"Shadows", L"Real sun shadows of units, buildings and trees. Ultra: a sharper shadow map with softer edges.",
      3, { L"Off", L"On", L"Ultra" }, 1, 1, 0, 1, 2 },
    { L"Ambient occlusion", L"Soft contact shading on the ground around everything that stands on it.",
      2, { L"Off", L"On" }, 1, 1, 0, 1, 3 },
    { L"World look", L"Colour per age (warm Stone Age ... cool Digital Age), a soft glow on bright areas, distance haze "
      L"and per-pixel lighting with highlights on units and buildings.", 2, { L"Off", L"On" }, 1, 1, 0, 1, 4 },
    { L"Water", L"Enhanced: moving waves, the sky and nearby ships and buildings reflected, sun glints and foam along the shore.",
      2, { L"Classic", L"Enhanced" }, 1, 1, 0, 1, 5 },
    { L"Weather", L"Auto: snow on winter maps and a rain shower now and then on grass maps. Snow or Rain: always, on every map.",
      4, { L"Off", L"Auto", L"Snow", L"Rain" }, 1, 1, 0, 1, 6 },
    { L"Engineer unit (World War I and later)", L"The German campaign's Engineer, trained at the Barracks from World War I: it builds "
      L"Barbed Wire and Pillboxes. Changes the rules: in multiplayer, all players need the same setting.",
      2, { L"Off", L"On" }, 1, 1, 0, 1, 7 },
};
static const int fps_vals[6] = { 60, 120, 144, 165, 240, 0 };
static const int hud_vals[3] = { 100, 115, 130 };
static const int scr_vals[4][2] = { { 1920, 1080 }, { 2560, 1440 }, { 3440, 1440 }, { 3840, 2160 } };
static int g_scr_w, g_scr_h;    /* the game's resolution in the registry (also when it is none of the four) */
static int g_mon_w, g_mon_h;    /* the monitor's own size */
/* presets: AA, shadows, AO, world, water, weather */
static const int presets[4][6] = { { 0, 0, 0, 0, 0, 0 }, { 1, 1, 0, 1, 1, 1 }, { 2, 1, 1, 1, 1, 1 }, { 3, 2, 1, 1, 1, 1 } };
/* 3.3: the living-world effects, one switch each ([World] keys) */
#define NCHIP 7
typedef struct { const wchar_t *label, *key, *hint; int on; } Chip;
static Chip chips[NCHIP] = {
    { L"Fire light", L"FireLight", L"Burning buildings, torches, fire arrows and cannon fire light up the ground and units around "
      L"them, with a flicker.", 1 },
    { L"Heat shimmer", L"HeatShimmer", L"The air above fires ripples, as heat does.", 1 },
    { L"Soft smoke", L"SoftSmoke", L"Smoke, dust and flames fade out where they meet the ground and walls: no hard cut lines.", 1 },
    { L"Wind", L"Wind", L"Trees sway in the wind, stronger while it rains.", 1 },
    { L"Cloud shadows", L"CloudShadows", L"Shadows of clouds drift slowly across the map.", 1 },
    { L"Wet & snow", L"GroundWeather", L"Snow settles on roofs, trees, rocks and the ground while it snows; after rain the ground "
      L"is darker, with shiny puddles, and then dries.", 1 },
    { L"Terrain detail", L"TerrainDetail", L"Depth and bumps on grass, dirt, rock and cliffs, lit by the sun. Strongest when you "
      L"zoom in.", 1 },
};
static int game_is_neoee(void);
/* 3.9.9: one launcher for every copy of the game: Empire Earth (GOG / Gold), its The Art of Conquest, and NeoEE's two */
enum { K_EE, K_AOC, K_NEO, K_NEOAOC, NK };
static int g_aoc;                /* this folder is The Art of Conquest (EE-AOC.exe): the renderer's settings only */
static int g_kind;               /* this copy */
static int row_hidden(int r);
static void copies_paint(void);
static void copies_hint(int k, wchar_t *h, int n);
static const wchar_t *gkey(void);
static void neoee_ui_rules(void);
static int g_neoee;             /* 3.4: NeoEE (the community's online lobby): 1 this game, 2 another folder */
static int neoee_found(void);
/* 3.5: the Engineer rules (EE2K\rules\dbtechtree.dat, active as Data\db\dbtechtree.dat) */
static int same_file(const wchar_t *a, const wchar_t *b)
{
    FILE *fa = _wfopen(a, L"rb"), *fb = _wfopen(b, L"rb");
    int same = fa && fb;
    while (same) {
        char x[16384], y[16384];
        size_t na = fread(x, 1, sizeof x, fa), nb = fread(y, 1, sizeof y, fb);
        if (na != nb || memcmp(x, y, na)) same = 0;
        if (!na) break;
    }
    if (fa) fclose(fa);
    if (fb) fclose(fb);
    return same;
}
static int g_keep_fps = -1;     /* a limit from the ini that is not one of the buttons */
static int g_keep_weather;      /* "snow" / "rain" forced in the ini */
static int g_renderer_other;    /* the original renderer is chosen (Safe Renderer.bat): leave it */
static int g_from_game;         /* opened by the game itself (--from-game): Play = let it go on */
static int g_restore;           /* Restore defaults was pressed: start from the default settings file */
static int g_exit_code = 2;     /* 0 = the game goes on (from the game), 2 = closed */

/* ------------------------------------------------------------------ state */
static HINSTANCE g_inst;
static HWND g_wnd;
static wchar_t g_dir[MAX_PATH], g_ini[MAX_PATH];
static float g_scale = 1;       /* DPI / 96 */
static int g_cw, g_ch;          /* client size */
static int g_fw, g_fh;          /* frame (supersampled) size */
static HDC g_fdc;
static HBITMAP g_fbm;
static DWORD *g_px;             /* frame pixels */
static DWORD *g_bg;             /* background at frame size */
static HFONT f_title, f_sub, f_label, f_pill, f_pillb, f_hint, f_hint2, f_btn, f_small, f_close, f_rv;
static int g_preset_base = -1;  /* the last preset chosen: shown as "High, changed" after a single setting is changed */
static const wchar_t *preset_names[4] = { L"Low", L"Medium", L"High", L"Ultra" };
static int g_hover_row = -1, g_hover_opt = -1, g_hover_btn = 0;   /* buttons: 1 play, 2 exit, 3 close, 4 settings file */
static int g_refresh;           /* monitor refresh rate */
static int g_resw, g_resh;
static int g_have_dgv;
static wchar_t g_status[256];
static int g_last_bad;                 /* 3.6: the last game did not close normally (report.inc) */
static int g_repair;                   /* 3.7: what needs a repair (repair.inc) */
static int g_update_click(void);        /* 3.9: a newer version can be fetched (update.inc) */
static int g_page;                      /* 3.9.3: 1 = the hotkeys page (hotkeys.inc) */
static void hk_paint(void);

/* ------------------------------------------------------------------ small helpers */
static void path(wchar_t *out, const wchar_t *rel) { _snwprintf(out, MAX_PATH, L"%s\\%s", g_dir, rel); out[MAX_PATH - 1] = 0; }
static int exists(const wchar_t *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
static int ini_int(const wchar_t *sec, const wchar_t *key, int def) { return (int)GetPrivateProfileIntW(sec, key, def, g_ini); }
static void ini_str(const wchar_t *sec, const wchar_t *key, const wchar_t *def, wchar_t *out, int n)
{
    GetPrivateProfileStringW(sec, key, def, out, n, g_ini);
}
static float ini_float(const wchar_t *sec, const wchar_t *key, float def)
{
    wchar_t b[32], d[32];
    _snwprintf(d, 32, L"%g", def);
    ini_str(sec, key, d, b, 32);
    return (float)_wtof(b);
}
/* The settings file is edited as text: only the value after "Key=" changes, every comment, blank
   line and the order stay as they are (WritePrivateProfileString may rewrite the whole file). A key
   that is missing is added at the end of its section; a missing section at the end of the file. */
static char *g_ib;                              /* the file, loaded by ini_load() */
static size_t g_in, g_icap;
static int g_idirty;
static void ini_load(void)
{
    free(g_ib); g_ib = NULL; g_in = g_icap = 0; g_idirty = 0;
    FILE *f = _wfopen(g_ini, L"rb");
    if (f) {
        fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
        g_icap = (size_t)(n > 0 ? n : 0) + 4096;
        g_ib = malloc(g_icap);
        g_in = fread(g_ib, 1, (size_t)(n > 0 ? n : 0), f);
        fclose(f);
    } else { g_icap = 4096; g_ib = malloc(g_icap); }
}
static void ini_splice(size_t at, size_t cut, const char *ins)
{
    size_t k = strlen(ins);
    if (g_in - cut + k + 1 > g_icap) { g_icap = g_in - cut + k + 4096; g_ib = realloc(g_ib, g_icap); }
    memmove(g_ib + at + k, g_ib + at + cut, g_in - at - cut);
    memcpy(g_ib + at, ins, k);
    g_in = g_in - cut + k;
    g_idirty = 1;
}
static void ini_set(const wchar_t *wsec, const wchar_t *wkey, const wchar_t *wv)
{
    char sec[64], key[64], v[128];
    WideCharToMultiByte(CP_ACP, 0, wsec, -1, sec, sizeof sec, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, wkey, -1, key, sizeof key, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, wv, -1, v, sizeof v, NULL, NULL);
    const char *nl = g_in && memchr(g_ib, '\r', g_in) ? "\r\n" : "\r\n";
    size_t i = 0, sec_end = (size_t)-1;
    int in_sec = 0;
    while (i < g_in) {
        size_t e = i;
        while (e < g_in && g_ib[e] != '\n') e++;
        size_t le = e;                                         /* line without its end */
        if (le > i && g_ib[le - 1] == '\r') le--;
        size_t s0 = i;
        while (s0 < le && (g_ib[s0] == ' ' || g_ib[s0] == '\t')) s0++;
        if (s0 < le && g_ib[s0] == '[') {
            if (in_sec) break;                                 /* the next section begins */
            const char *c = memchr(g_ib + s0, ']', le - s0);
            in_sec = c && (size_t)(c - (g_ib + s0 + 1)) == strlen(sec) && !_strnicmp(g_ib + s0 + 1, sec, strlen(sec));
        } else if (in_sec && s0 < le && g_ib[s0] != ';' && g_ib[s0] != '#') {
            const char *eq = memchr(g_ib + s0, '=', le - s0);
            if (eq) {
                size_t kl = (size_t)(eq - (g_ib + s0));
                while (kl && (g_ib[s0 + kl - 1] == ' ' || g_ib[s0 + kl - 1] == '\t')) kl--;
                if (kl == strlen(key) && !_strnicmp(g_ib + s0, key, kl)) {
                    size_t vs = (size_t)(eq - g_ib) + 1;
                    ini_splice(vs, le - vs, v);
                    return;
                }
                sec_end = e < g_in ? e + 1 : e;                 /* after the last key line of the section */
            }
        }
        if (in_sec && sec_end == (size_t)-1 && s0 < le && g_ib[s0] == '[') sec_end = e < g_in ? e + 1 : e;
        i = e < g_in ? e + 1 : e;
    }
    char line[256];
    if (in_sec) {
        if (sec_end == (size_t)-1) sec_end = i;
        if (sec_end > 0 && sec_end == g_in && g_ib[g_in - 1] != '\n') ini_splice(g_in, 0, nl), sec_end = g_in;
        snprintf(line, sizeof line, "%s=%s%s", key, v, nl);
        ini_splice(sec_end, 0, line);
    } else {
        if (g_in && g_ib[g_in - 1] != '\n') ini_splice(g_in, 0, nl);
        snprintf(line, sizeof line, "%s[%s]%s%s=%s%s", g_in ? nl : "", sec, nl, key, v, nl);
        ini_splice(g_in, 0, line);
    }
}
static int ini_save(void)
{
    if (!g_idirty) return 1;
    FILE *f = _wfopen(g_ini, L"wb");
    if (!f) return 0;
    size_t w = fwrite(g_ib, 1, g_in, f);
    fclose(f);
    g_idirty = 0;
    return w == g_in;
}
static void ini_seti(const wchar_t *sec, const wchar_t *key, int v) { wchar_t b[16]; _snwprintf(b, 16, L"%d", v); ini_set(sec, key, b); }
static int L2F(float v) { return (int)floorf(v * g_scale * SS + 0.5f); }   /* logical -> frame pixels */

static DWORD rgb(int r, int g, int b) { return (DWORD)r << 16 | (DWORD)g << 8 | (DWORD)b; }
static COLORREF cref(DWORD c) { return RGB(c >> 16 & 255, c >> 8 & 255, c & 255); }

/* ------------------------------------------------------------------ pixel drawing (frame buffer) */
static void blend(DWORD *d, DWORD c, int a)
{
    if (a <= 0) return;
    if (a >= 255) { *d = c; return; }
    int dr = *d >> 16 & 255, dg = *d >> 8 & 255, db = *d & 255;
    int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255;
    *d = (DWORD)(dr + (r - dr) * a / 255) << 16 | (DWORD)(dg + (g - dg) * a / 255) << 8 | (DWORD)(db + (b - db) * a / 255);
}
static int in_round(float px, float py, float x0, float y0, float x1, float y1, float r)
{
    if (px < x0 || py < y0 || px >= x1 || py >= y1) return 0;
    float cx = px < x0 + r ? x0 + r : (px > x1 - r ? x1 - r : px), cy = py < y0 + r ? y0 + r : (py > y1 - r ? y1 - r : py);
    float dx = px - cx, dy = py - cy;
    return dx * dx + dy * dy <= r * r;
}
/* logical rectangle; fill with colour c at alpha a, then an outline of t logical px (0 = none) */
static void round_rect(float x, float y, float w, float h, float r, DWORD fill, int fa, DWORD line, int la, float t)
{
    float X0 = x * g_scale * SS, Y0 = y * g_scale * SS, X1 = (x + w) * g_scale * SS, Y1 = (y + h) * g_scale * SS;
    float R = r * g_scale * SS, T = t * g_scale * SS;
    int ix0 = (int)X0, iy0 = (int)Y0, ix1 = (int)ceilf(X1), iy1 = (int)ceilf(Y1);
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > g_fw) ix1 = g_fw;
    if (iy1 > g_fh) iy1 = g_fh;
    for (int py = iy0; py < iy1; py++)
        for (int px = ix0; px < ix1; px++) {
            float fx = px + 0.5f, fy = py + 0.5f;
            if (!in_round(fx, fy, X0, Y0, X1, Y1, R)) continue;
            DWORD *d = g_px + (size_t)py * g_fw + px;
            int inner = T <= 0 || in_round(fx, fy, X0 + T, Y0 + T, X1 - T, Y1 - T, R - T > 0 ? R - T : 0);
            if (inner) blend(d, fill, fa);
            else blend(d, line, la);
        }
}
static const DWORD era[14] = { 0xe8a048, 0xe7a851, 0xe5b05a, 0xe4b862, 0xe3c06b, 0xd4c678, 0xb6c98b,
                               0x98cd9d, 0x79d0b0, 0x5bd4c2, 0x5dc8d2, 0x63bbe1, 0x68adf0, 0x6ea0ff };
static DWORD era_at(float t)
{
    if (t <= 0) return era[0];
    if (t >= 1) return era[13];
    float f = t * 13;
    int i = (int)f;
    float k = f - i;
    DWORD a = era[i], b = era[i + 1];
    return rgb((int)((a >> 16 & 255) + ((int)(b >> 16 & 255) - (int)(a >> 16 & 255)) * k),
               (int)((a >> 8 & 255) + ((int)(b >> 8 & 255) - (int)(a >> 8 & 255)) * k),
               (int)((a & 255) + ((int)(b & 255) - (int)(a & 255)) * k));
}
/* the epoch timeline: a gradient line with 14 small nodes */
static void timeline(float x0, float x1, float y)
{
    int X0 = L2F(x0), X1 = L2F(x1), Y = L2F(y), t = L2F(1) > 1 ? L2F(1) : 1;
    for (int py = Y; py < Y + t && py < g_fh; py++)
        for (int px = X0; px < X1; px++) blend(g_px + (size_t)py * g_fw + px, era_at((float)(px - X0) / (X1 - X0)), 200);
    for (int i = 0; i < 14; i++) {
        float cx = x0 + (x1 - x0) * i / 13.0f;
        round_rect(cx - 4, y - 3.5f, 8, 8, 4, 0x0a1424, 255, era[i], 255, 1.5f);
    }
}

/* ------------------------------------------------------------------ text */
static void text(HFONT f, DWORD c, float x, float y, float w, float h, UINT fmt, const wchar_t *s)
{
    RECT r = { L2F(x), L2F(y), L2F(x + w), L2F(y + h) };
    SelectObject(g_fdc, f);
    SetTextColor(g_fdc, cref(c));
    SetBkMode(g_fdc, TRANSPARENT);
    DrawTextW(g_fdc, s, -1, &r, fmt | DT_NOPREFIX);
}
static HFONT font(const wchar_t *face, float size, int weight, const wchar_t *fallback)
{
    HFONT f = CreateFontW(-L2F(size), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                          ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
    wchar_t got[64] = { 0 };
    HGDIOBJ o = SelectObject(g_fdc, f);
    GetTextFaceW(g_fdc, 64, got);
    SelectObject(g_fdc, o);
    if (_wcsicmp(got, face)) {
        DeleteObject(f);
        f = CreateFontW(-L2F(size), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                        ANTIALIASED_QUALITY, DEFAULT_PITCH, fallback);
    }
    return f;
}
static void make_fonts(void)
{
    HFONT *all[] = { &f_title, &f_sub, &f_label, &f_pill, &f_pillb, &f_hint, &f_hint2, &f_btn, &f_small, &f_close, &f_rv };
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) if (*all[i]) { DeleteObject(*all[i]); *all[i] = NULL; }
    f_title = font(L"EE2K Title", 40, FW_BOLD, L"Georgia");
    f_rv = font(L"EE2K UI", 17, FW_BOLD, L"Segoe UI");
    f_sub = font(L"EE2K UI", 13, FW_BOLD, L"Segoe UI");
    f_label = font(L"EE2K UI", 15.5f, FW_NORMAL, L"Segoe UI");
    f_pill = font(L"EE2K UI", 14.5f, FW_NORMAL, L"Segoe UI");
    f_pillb = font(L"EE2K UI", 14.5f, FW_BOLD, L"Segoe UI");
    f_hint = font(L"EE2K UI", 14.5f, FW_NORMAL, L"Segoe UI");
    f_hint2 = font(L"EE2K UI", 13, FW_NORMAL, L"Segoe UI");
    f_btn = font(L"EE2K UI", 19, FW_BOLD, L"Segoe UI");
    f_small = font(L"EE2K UI", 13, FW_NORMAL, L"Segoe UI");
    f_close = font(L"Segoe UI", 26, FW_NORMAL, L"Arial");
}

/* text coloured along the epoch timeline (gold to blue), for the Re-Vision name */
static void text_gradient(HFONT f, float x, float y, float w, float h, UINT fmt, const wchar_t *s)
{
    int X = L2F(x), Y = L2F(y), W = L2F(x + w) - X, H = L2F(y + h) - Y;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(g_fdc);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bm) { DeleteDC(dc); return; }
    HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, f);
    memset(bits, 0, (size_t)W * H * 4);
    SetTextColor(dc, RGB(255, 255, 255));
    SetBkMode(dc, TRANSPARENT);
    RECT r = { 0, 0, W, H };
    SIZE ext;
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &ext);
    DrawTextW(dc, s, -1, &r, fmt | DT_NOPREFIX);
    GdiFlush();
    const DWORD *p = bits;
    int tw = ext.cx > 0 ? ext.cx : W;
    for (int yy = 0; yy < H && Y + yy < g_fh; yy++)
        for (int xx = 0; xx < W && X + xx < g_fw; xx++) {
            DWORD c = p[yy * W + xx];
            int a = (int)((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3;
            if (a) blend(g_px + (size_t)(Y + yy) * g_fw + X + xx, era_at((float)xx / tw * 0.92f), a);
        }
    SelectObject(dc, of); SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc);
}

/* ------------------------------------------------------------------ layout */
#define COLX(c) ((c) ? 506.0f : 44.0f)
#define COLW 430.0f
#define ROWY(l) (166.0f + TOPB + (l) * 60.0f)
static void pill_rect(int r, int i, float *x, float *y, float *w, float *h)
{
    const Row *R = &rows[r];
    float gap = 8, pw = (COLW - gap * (R->n - 1)) / R->n;
    *x = COLX(R->col) + i * (pw + gap); *y = ROWY(R->line) + 22; *w = pw; *h = 32;
}
static void btn_rect(int b, float *x, float *y, float *w, float *h)
{
    if (b == 1) { *x = LW - 44 - 230; *y = LH - 76; *w = 230; *h = 50; }
    else if (b == 2) { *x = LW - 44 - 230 - 14 - 120; *y = LH - 76; *w = 120; *h = 50; }
    else if (b == 3) { *x = LW - 52; *y = 16; *w = 36; *h = 36; }
    else if (b == 4) { *x = 44; *y = LH - 46; *w = 150; *h = 22; }
    else if (b == 6) { *x = 356; *y = LH - 46; *w = 0; *h = 22; }        /* 6: online play (NeoEE): 3.9.9 the NeoEE card */
    else if (b == 7) { *x = LW - 64 - 190; *y = 24; *w = 190; *h = 22; } /* 7: report a problem (3.6) */
    else if (b == 9) { *x = 560; *y = 24; *w = g_aoc ? 0 : 120; *h = 22; } /* 9: hotkeys (3.9.3) */
    else if (b == 8) { *x = 44; *y = LH - 74; *w = g_repair || g_update_click() ? 520 : 0; *h = 22; }   /* 8: the status line, when a repair is needed (3.7) */
    else if (b >= 20) {                                                  /* 20..23: the game picker (3.9.9) */
        float gap = 10, cw = (LW - 88 - gap * (NK - 1)) / NK;
        *x = 44 + (b - 20) * (cw + gap); *y = 116; *w = cw; *h = 52;
    }
    else if (b >= 10) {                                                  /* 10..: the living-world switches */
        float gap = 8, cw = (LW - 88 - gap * (NCHIP - 1)) / NCHIP;
        *x = 44 + (b - 10) * (cw + gap); *y = 778 + TOPB; *w = cw; *h = 34;
    }
    else { *x = 210; *y = LH - 46; *w = 120; *h = 22; }                 /* 5: restore defaults */
}
static int inside(float px, float py, float x, float y, float w, float h) { return px >= x && py >= y && px < x + w && py < y + h; }

static void hit(int mx, int my, int *row, int *opt, int *btn)
{
    float x = mx / g_scale, y = my / g_scale, bx, by, bw, bh;
    *row = -1; *opt = -1; *btn = 0;
    for (int b = 1; b <= 9; b++) { btn_rect(b, &bx, &by, &bw, &bh); if (inside(x, y, bx, by, bw, bh)) { *btn = b; return; } }
    for (int b = 10; b < 10 + NCHIP; b++) { btn_rect(b, &bx, &by, &bw, &bh); if (inside(x, y, bx, by, bw, bh)) { *btn = b; return; } }
    for (int b = 20; b < 20 + NK; b++) { btn_rect(b, &bx, &by, &bw, &bh); if (inside(x, y, bx, by, bw, bh)) { *btn = b; return; } }
    for (int r = 0; r < NROWS; r++) {
        if (row_hidden(r)) continue;
        if (inside(x, y, COLX(rows[r].col), ROWY(rows[r].line) - 4, COLW, 60)) *row = r;
        for (int i = 0; i < rows[r].n; i++) {
            pill_rect(r, i, &bx, &by, &bw, &bh);
            if (inside(x, y, bx, by, bw, bh)) { *row = r; *opt = i; return; }
        }
    }
}

/* ------------------------------------------------------------------ presets */
static void apply_preset(int p)
{
    int *dst[6] = { &rows[R_AA].sel, &rows[R_SHADOWS].sel, &rows[R_AO].sel, &rows[R_WORLD].sel, &rows[R_WATER].sel, &rows[R_WEATHER].sel };
    for (int k = 0; k < 6; k++) *dst[k] = presets[p][k];
    for (int k = 0; k < NCHIP; k++) chips[k].on = p > 0;
    g_keep_weather = 0;
}
static void detect_preset(void)
{
    rows[R_PRESET].sel = -1;
    for (int p = 0; p < 4; p++) {
        int ok = rows[R_AA].sel == presets[p][0] && rows[R_SHADOWS].sel == presets[p][1] && rows[R_AO].sel == presets[p][2] &&
                 rows[R_WORLD].sel == presets[p][3] && rows[R_WATER].sel == presets[p][4] && rows[R_WEATHER].sel == presets[p][5];
        for (int k = 0; k < NCHIP; k++) if (chips[k].on != (p > 0)) ok = 0;
        if (ok) { rows[R_PRESET].sel = p; return; }
    }
}

/* ------------------------------------------------------------------ paint */
static void paint(HDC wdc)
{
    memcpy(g_px, g_bg, (size_t)g_fw * g_fh * 4);
    /* header */
    text(f_title, 0xf0c16a, 44, 18, 700, 52, DT_LEFT | DT_SINGLELINE, L"EMPIRE EARTH");
    text_gradient(f_rv, 47, 68, 420, 24, DT_LEFT | DT_SINGLELINE, L"R E - V I S I O N");
    text(f_small, 0x7d8ea6, LW - 344, 74, 284, 20, DT_RIGHT | DT_SINGLELINE, VERSION);
    timeline(44, LW - 44, 104);
    /* 3.6: report a problem */
    {
        float x, y, w, h;
        btn_rect(9, &x, &y, &w, &h);                 /* 3.9.3 */
        text(f_small, g_hover_btn == 9 ? 0xffffff : 0x5dc8d2, x, y, w, h, DT_LEFT | DT_SINGLELINE, L"Hotkeys");
        if (g_hover_btn == 9) round_rect(x, y + 17, 54, 1, 0, 0xffffff, 200, 0, 0, 0);
        btn_rect(7, &x, &y, &w, &h);
        text(f_small, g_hover_btn == 7 ? 0xffffff : g_last_bad ? 0xf0c16a : 0x5dc8d2, x, y, w, h, DT_RIGHT | DT_SINGLELINE,
             L"Report a problem");
        if (g_hover_btn == 7) round_rect(x + w - 108, y + 17, 108, 1, 0, 0xffffff, 200, 0, 0, 0);
    }
    /* close */
    {
        float x, y, w, h;
        btn_rect(3, &x, &y, &w, &h);
        if (g_hover_btn == 3) round_rect(x, y, w, h, 8, 0x8a2a2a, 200, 0, 0, 0);
        text(f_close, g_hover_btn == 3 ? 0xffffff : 0xa9b8cc, x, y - 1, w, h, DT_CENTER | DT_VCENTER | DT_SINGLELINE, L"\x00d7");
    }
    /* the two columns */
    const wchar_t *heads[2] = { L"DISPLAY  &  PERFORMANCE", L"GRAPHICS" };
    for (int c = 0; c < 2; c++) {
        round_rect(COLX(c) - 16, 124 + TOPB, COLW + 32, 602, 12, 0x08111f, 190, 0x2a4560, 255, 1);
        text(f_sub, 0x5dc8d2, COLX(c), 136 + TOPB, COLW, 20, DT_LEFT | DT_SINGLELINE, heads[c]);
    }
    copies_paint();                                                       /* 3.9.9 */
    if (g_aoc) {   /* The Art of Conquest: no Re-Vision menus or HUD there, so no screen or HUD size */
        text(f_pillb, 0xf0c16a, COLX(0), ROWY(0) - 2, COLW, 22, DT_LEFT | DT_SINGLELINE, L"The Art of Conquest");
        text(f_hint2, 0xa9b8cc, COLX(0), ROWY(0) + 22, COLW, 80, DT_LEFT | DT_WORDBREAK,
             L"Re-Vision gives The Art of Conquest the new graphics: the settings here are for its own copy. "
             L"Its screen size is set in the game's own options.");
    }
    for (int r = 0; r < NROWS; r++) {
        Row *R = &rows[r];
        if (row_hidden(r)) continue;
        float lx = COLX(R->col), ly = ROWY(R->line);
        int hov = g_hover_row == r;
        wchar_t lab[96];
        _snwprintf(lab, 96, L"%s", R->label);
        if (r == R_PRESET && R->sel < 0) {
            if (g_preset_base >= 0) _snwprintf(lab, 96, L"%s  \x2014  %s, changed", R->label, preset_names[g_preset_base]);
            else _snwprintf(lab, 96, L"%s  \x2014  custom", R->label);
        }
        if (r == R_FPS && g_keep_fps > 0 && R->sel < 0) _snwprintf(lab, 96, L"%s  \x2014  %d (from the settings file)", R->label, g_keep_fps);
        if (r == R_SCREEN && R->sel < 0) _snwprintf(lab, 96, L"%s  \x2014  %d \x00d7 %d (chosen in the game)", R->label, g_scr_w, g_scr_h);
        text(f_label, hov ? 0xffffff : 0xd5deea, lx, ly - 2, COLW, 22, DT_LEFT | DT_SINGLELINE, lab);
        for (int i = 0; i < R->n; i++) {
            float x, y, w, h;
            pill_rect(r, i, &x, &y, &w, &h);
            int sel = R->sel == i, dis = (R->disabled_mask >> i) & 1, ph = hov && g_hover_opt == i && !dis;
            DWORD fill = sel ? 0x1c4a6e : (ph ? 0x13263f : 0x0c1729);
            DWORD line = sel ? 0x5dc8d2 : (ph ? 0x4a9aa6 : 0x2a4560);
            round_rect(x, y, w, h, 7, fill, 235, line, 255, sel ? 2.0f : 1.0f);
            DWORD tc = dis ? 0x4a5a6c : (sel ? 0xffffff : (ph ? 0xe6f4ff : 0xa9b8cc));
            text(sel ? f_pillb : f_pill, tc, x, y + 1, w, h, DT_CENTER | DT_VCENTER | DT_SINGLELINE, R->opt[i]);
            if (r == R_SCREEN && scr_vals[i][0] == g_mon_w && scr_vals[i][1] == g_mon_h)   /* the monitor's own size */
                round_rect(x + w / 2 - 2.5f, y + h - 6, 5, 3, 1.5f, 0xf0c16a, 255, 0, 0, 0);
            if (r == R_FPS && fps_vals[i] && fps_vals[i] == g_refresh)      /* the monitor's own rate */
                round_rect(x + w / 2 - 2.5f, y + h - 6, 5, 3, 1.5f, 0xf0c16a, 255, 0, 0, 0);
        }
    }
    /* 3.3: the living world */
    round_rect(28, 742 + TOPB, LW - 56, 86, 12, 0x08111f, 190, 0x2a4560, 255, 1);
    text(f_sub, 0x5dc8d2, 44, 752 + TOPB, 600, 20, DT_LEFT | DT_SINGLELINE, L"LIVING WORLD");
    for (int k = 0; k < NCHIP; k++) {
        float x, y, w, h;
        btn_rect(10 + k, &x, &y, &w, &h);
        int on = chips[k].on, ph = g_hover_btn == 10 + k;
        round_rect(x, y, w, h, 7, on ? 0x1c4a6e : (ph ? 0x13263f : 0x0c1729), 235, on ? 0x5dc8d2 : (ph ? 0x4a9aa6 : 0x2a4560), 255,
                   on ? 2.0f : 1.0f);
        round_rect(x + w - 11, y + 5, 6, 6, 3, on ? 0x7cf0a0 : 0x3a4a5c, 255, 0, 0, 0);       /* on / off lamp in the corner */
        text(on ? f_pillb : f_pill, on ? 0xffffff : (ph ? 0xe6f4ff : 0x8a9ab0), x, y + 1, w, h,
             DT_CENTER | DT_VCENTER | DT_SINGLELINE, chips[k].label);
    }
    /* help for what the mouse is over */
    {
        float x = 44, y = 651 + TOPB, w = COLW;
        round_rect(x - 8, y - 7, COLW + 16, 78, 10, 0x0e1c30, 200, 0x2a4560, 160, 1);
        int r = g_hover_row >= 0 ? g_hover_row : -1;
        wchar_t h[512];
        if (r == R_FPS)
            _snwprintf(h, 512, L"The highest frame rate the game runs at. Your monitor runs at %d Hz (the gold mark); a limit at or "
                       L"below that keeps the game smooth, cooler and quieter. \"No limit\" lets it run as fast as it can.", g_refresh);
        else if (r == R_SCREEN)
            _snwprintf(h, 512, L"The game's resolution. Your monitor is %d \x00d7 %d (the gold mark): its own size gives the sharpest "
                       L"picture. Other sizes are scaled to fill the screen. Menus and HUD are made for each size.", g_mon_w, g_mon_h);
        else if (r == R_START && g_aoc)
            _snwprintf(h, 512, L"On: starting \"EE-AOC.exe\" directly (GOG Galaxy, the game's own shortcut) opens this "
                       L"launcher first. Off: the game starts with the last settings.");
        else if (r == R_ENGINEER && game_is_neoee())
            _snwprintf(h, 512, L"The German campaign's Engineer, trained at the Barracks from World War I: it builds Barbed Wire and "
                       L"Pillboxes. Changes the rules: online, every player needs the same setting - keep it Off to play with "
                       L"NeoEE players who don't have Re-Vision.");
        else if (r >= 0) _snwprintf(h, 512, L"%s", rows[r].hint);
        else if (g_hover_btn >= 20) copies_hint(g_hover_btn - 20, h, 512);
        else if (g_hover_btn >= 10) _snwprintf(h, 512, L"%s  %s", chips[g_hover_btn - 10].hint,
                                               chips[g_hover_btn - 10].on ? L"(On: click to turn off.)" : L"(Off: click to turn on.)");
        else if (g_hover_btn == 6) _snwprintf(h, 512, g_neoee == 1 ?
                                         L"This is NeoEE's copy of the game: Multiplayer > Internet opens its online lobby. When you host, "
                                         L"Re-Vision asks your router to open the game's ports and only you as the host set the game speed." :
                                         g_neoee == 2 ?
                                         L"NeoEE is installed in its own folder (\"Neo Empire Earth\"): that copy of the game is the one for "
                                         L"online play. Run Re-Vision Setup again: it finds NeoEE and puts Re-Vision there too." :
                                         L"NeoEE (neoee.net) brings back the game's online lobby, so players find each other without typing "
                                         L"an IP address. Click to open its website; install it, then Re-Vision works on top of it.");
        else if (g_hover_btn == 8 && !g_repair) _snwprintf(h, 512, L"A newer Re-Vision is on GitHub. A click downloads its Setup and "
                                         L"starts it: it updates every copy of the game, keeps your settings and opens the launcher again.");
        else if (g_hover_btn == 8) _snwprintf(h, 512, L"Something changed Re-Vision's files (NeoEE's updater does that). A click "
                                         L"repairs the game's exe, the renderer, the menus and HUD. Windows may ask for permission once.");
        else if (g_hover_btn == 9) _snwprintf(h, 512, L"Change the letters of the unit commands: Stop, Attack Ground, Patrol, "
                                         L"Unload, Garrison and the others. Online play is not affected.");
        else if (g_hover_btn == 7) _snwprintf(h, 512, L"Saves a report on your Desktop to send when the game crashed or "
                                         L"froze: your PC and game, the settings and the end of the logs, with the names from this PC "
                                         L"taken out. Nothing is sent by itself.");
        else if (g_hover_btn == 5) _snwprintf(h, 512, L"Puts every setting back to the Re-Vision defaults (High quality, 100%% HUD, "
                                         L"no frame rate limit), including the ones only in the settings file. Saved when you press Play.");
        else if (g_from_game) _snwprintf(h, 512, L"The game is waiting: press Play to start it with these settings, or Exit to "
                                    L"close it. During a game, F12 opens the graphics settings.");
        else _snwprintf(h, 512, L"Point at a setting to see what it does. Play saves the settings and starts the game; "
                        L"Esc closes the launcher. During a game, F12 opens the graphics settings.");
        HFONT hf = f_hint;                   /* three lines fit; a longer text gets the smaller font */
        {
            RECT m = { 0, 0, L2F(w - 8), 0 };
            SelectObject(g_fdc, f_hint);
            DrawTextW(g_fdc, h, -1, &m, DT_LEFT | DT_WORDBREAK | DT_CALCRECT | DT_NOPREFIX);
            if (m.bottom > L2F(67)) hf = f_hint2;
        }
        text(hf, 0xb8c7dc, x, y, w - 8, 68, DT_LEFT | DT_WORDBREAK, h);
    }
    /* footer */
    {
        wchar_t info[160];
        _snwprintf(info, 160, L"Monitor %d \x00d7 %d   \x00b7   %d Hz", g_mon_w, g_mon_h, g_refresh);
        text(f_small, g_hover_btn == 8 ? 0xffffff : (g_repair || g_last_bad || g_update_click()) ? 0xf0c16a : 0x7d8ea6, 44, LH - 72, 520, 20,
             DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, g_status[0] ? g_status : info);
        if (g_hover_btn == 8) round_rect(44, LH - 54, 330, 1, 0, 0xffffff, 200, 0, 0, 0);
        float x, y, w, h;
        btn_rect(4, &x, &y, &w, &h);
        text(f_small, g_hover_btn == 4 ? 0xffffff : 0x5dc8d2, x, y, w, h, DT_LEFT | DT_SINGLELINE, L"Open the settings file");
        if (g_hover_btn == 4) round_rect(x, y + 17, 136, 1, 0, 0xffffff, 200, 0, 0, 0);
        btn_rect(5, &x, &y, &w, &h);
        text(f_small, g_hover_btn == 5 ? 0xffffff : (g_restore ? 0xf0c16a : 0x5dc8d2), x, y, w, h, DT_LEFT | DT_SINGLELINE,
             g_restore ? L"Defaults restored" : L"Restore defaults");
        if (g_hover_btn == 5) round_rect(x, y + 17, g_restore ? 110 : 104, 1, 0, 0xffffff, 200, 0, 0, 0);
        btn_rect(6, &x, &y, &w, &h);
        btn_rect(2, &x, &y, &w, &h);
        round_rect(x, y, w, h, 10, g_hover_btn == 2 ? 0x13263f : 0x0c1729, 235, 0x2a4560, 255, 1);
        text(f_btn, g_hover_btn == 2 ? 0xffffff : 0xa9b8cc, x, y, w, h, DT_CENTER | DT_VCENTER | DT_SINGLELINE, L"Exit");
        btn_rect(1, &x, &y, &w, &h);
        int hp = g_hover_btn == 1;
        round_rect(x - 3, y - 3, w + 6, h + 6, 13, 0xf0c16a, hp ? 70 : 35, 0, 0, 0);           /* glow */
        round_rect(x, y, w, h, 10, hp ? 0x24507a : 0x183a5c, 255, 0xf0c16a, 255, 2);
        text(f_btn, 0xfff4d6, x, y, w, h, DT_CENTER | DT_VCENTER | DT_SINGLELINE, L"PLAY");
    }
    if (g_page) hk_paint();                    /* 3.9.3: the hotkeys page over the settings */
    GdiFlush();
    SetStretchBltMode(wdc, HALFTONE);
    SetBrushOrgEx(wdc, 0, 0, NULL);
    StretchBlt(wdc, 0, 0, g_cw, g_ch, g_fdc, 0, 0, g_fw, g_fh, SRCCOPY);
}

/* ------------------------------------------------------------------ resources: background picture and fonts */
static void *res(int id, DWORD *size)
{
    HRSRC r = FindResourceW(g_inst, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA);
    if (!r) return NULL;
    HGLOBAL g = LoadResource(g_inst, r);
    *size = SizeofResource(g_inst, r);
    return g ? LockResource(g) : NULL;
}
static void load_fonts(void)
{
    int ids[3] = { IDR_FTITLE, IDR_FUI, IDR_FUIB };
    for (int i = 0; i < 3; i++) {
        DWORD n = 0, cnt = 0;
        void *p = res(ids[i], &n);
        if (p) AddFontMemResourceEx(p, n, NULL, &cnt);
    }
}
static void build_frame(void)
{
    if (g_fbm) { DeleteObject(g_fbm); g_fbm = NULL; }
    free(g_bg); g_bg = NULL;
    g_cw = (int)(LW * g_scale + 0.5f); g_ch = (int)(LH * g_scale + 0.5f);
    g_fw = g_cw * SS; g_fh = g_ch * SS;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = g_fw; bi.bmiHeader.biHeight = -g_fh;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    if (!g_fdc) g_fdc = CreateCompatibleDC(NULL);
    g_fbm = CreateDIBSection(g_fdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    g_px = bits;
    SelectObject(g_fdc, g_fbm);
    g_bg = malloc((size_t)g_fw * g_fh * 4);
    /* the background: the Epoch Timeline sky (a JPEG in the resources), else a plain gradient */
    int done = 0;
    DWORD n = 0;
    void *jpg = res(IDR_BG, &n);
    if (jpg) {
        HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, n);
        if (h) {
            memcpy(GlobalLock(h), jpg, n); GlobalUnlock(h);
            IStream *st = NULL;
            IPicture *pic = NULL;
            if (SUCCEEDED(CreateStreamOnHGlobal(h, TRUE, &st)) &&
                SUCCEEDED(OleLoadPicture(st, (LONG)n, FALSE, &IID_IPicture, (void **)&pic)) && pic) {
                OLE_XSIZE_HIMETRIC hw; OLE_YSIZE_HIMETRIC hh;
                IPicture_get_Width(pic, &hw); IPicture_get_Height(pic, &hh);
                HDC sdc = GetDC(NULL);
                int pw = MulDiv(hw, GetDeviceCaps(sdc, LOGPIXELSX), 2540), ph = MulDiv(hh, GetDeviceCaps(sdc, LOGPIXELSY), 2540);
                ReleaseDC(NULL, sdc);
                /* draw at its own size first, then reduce smoothly to the frame */
                BITMAPINFO b2 = bi;
                b2.bmiHeader.biWidth = pw; b2.bmiHeader.biHeight = -ph;
                void *b2bits = NULL;
                HDC tdc = CreateCompatibleDC(NULL);
                HBITMAP tbm = CreateDIBSection(tdc, &b2, DIB_RGB_COLORS, &b2bits, NULL, 0);
                if (tbm) {
                    HGDIOBJ o = SelectObject(tdc, tbm);
                    IPicture_Render(pic, tdc, 0, 0, pw, ph, 0, hh, hw, -hh, NULL);
                    SetStretchBltMode(g_fdc, HALFTONE);
                    SetBrushOrgEx(g_fdc, 0, 0, NULL);
                    StretchBlt(g_fdc, 0, 0, g_fw, g_fh, tdc, 0, 0, pw, ph, SRCCOPY);
                    GdiFlush();
                    SelectObject(tdc, o);
                    DeleteObject(tbm);
                    done = 1;
                }
                DeleteDC(tdc);
            }
            if (pic) IPicture_Release(pic);
            if (st) IStream_Release(st); else GlobalFree(h);
        }
    }
    if (!done)
        for (int y = 0; y < g_fh; y++)
            for (int x = 0; x < g_fw; x++) {
                int k = 30 - y * 22 / g_fh;
                g_px[(size_t)y * g_fw + x] = rgb(6 + k / 4, 10 + k / 3, 18 + k);
            }
    memcpy(g_bg, g_px, (size_t)g_fw * g_fh * 4);
    make_fonts();
}

/* ------------------------------------------------------------------ settings: read */
/* 3.1: the interface data for a screen size and HUD size: EE2K\screen\<w>x<h>\<hud> (3.0 had only
   EE2K\hud\<hud>, for 2560x1440). Returns 1 when that set is there. */
static int screen_set(int scr, int hud, wchar_t *out)
{
    wchar_t p[MAX_PATH], f[MAX_PATH];
    int w = scr >= 0 ? scr_vals[scr][0] : 2560, h = scr >= 0 ? scr_vals[scr][1] : 1440;
    _snwprintf(p, MAX_PATH, L"%s\\EE2K\\screen\\%dx%d\\%d", g_dir, w, h, hud);
    _snwprintf(f, MAX_PATH, L"%s\\dbuicontrols.dat", p);
    if (!exists(f) && w == 2560 && h == 1440) {
        _snwprintf(p, MAX_PATH, L"%s\\EE2K\\hud\\%d", g_dir, hud);
        _snwprintf(f, MAX_PATH, L"%s\\dbuicontrols.dat", p);
    }
    if (!exists(f)) return 0;
    if (out) wcscpy(out, p);
    return 1;
}

static void read_state(void)
{
    wchar_t p[MAX_PATH], b[64];
    /* HUD size */
    path(p, L"EE2K-backup\\hudsize.txt");
    FILE *f = _wfopen(p, L"rb");
    int hud = 100;
    if (f) {
        char t[16] = { 0 };
        fread(t, 1, 15, f); fclose(f);
        const char *q = t;
        if ((unsigned char)q[0] == 0xef) q += 3;                        /* UTF-8 BOM */
        else if ((unsigned char)q[0] == 0xff) { char u[8] = { t[2], t[4], t[6], 0 }; hud = atoi(u); q = NULL; }   /* UTF-16 */
        if (q) hud = atoi(q);
    }
    for (int i = 0; i < 3; i++) if (hud_vals[i] == hud) rows[R_HUD].sel = i;
    for (int i = 0; i < 3; i++) if (!screen_set(1, hud_vals[i], NULL)) rows[R_HUD].disabled_mask |= 1 << i;
    /* frame rate */
    int lim = ini_int(L"Renderer", L"FrameRateLimit", 0);
    rows[R_FPS].sel = -1;
    for (int i = 0; i < 6; i++) if (fps_vals[i] == lim) rows[R_FPS].sel = i;
    if (rows[R_FPS].sel < 0) g_keep_fps = lim;
    ini_str(L"Renderer", L"VSync", L"game", b, 64);
    if (!_wcsicmp(b, L"on") || !wcscmp(b, L"1")) rows[R_VSYNC].sel = 1;
    else if (!_wcsicmp(b, L"off") || !wcscmp(b, L"0")) rows[R_VSYNC].sel = 0;
    else {                                    /* "game": the game's own Vertical Sync check box */
        HKEY k;
        DWORD v = 0, n = sizeof v;
        if (!RegOpenKeyExW(HKEY_CURRENT_USER, gkey(), 0, KEY_READ, &k)) {
            RegQueryValueExW(k, L"Wait for VSync", NULL, NULL, (BYTE *)&v, &n);
            RegCloseKey(k);
        }
        rows[R_VSYNC].sel = v ? 1 : 0;
    }
    rows[R_COUNTER].sel = ini_int(L"Renderer", L"FrameRateCounter", 0) ? 1 : 0;
    /* renderer */
    {
        wchar_t rn[64] = L"";
        HKEY k;
        DWORD n = sizeof rn;
        if (!RegOpenKeyExW(HKEY_CURRENT_USER, gkey(), 0, KEY_READ, &k)) {
            RegQueryValueExW(k, L"Rasterizer Name", NULL, NULL, (BYTE *)rn, &n);
            RegCloseKey(k);
        }
        ini_str(L"Renderer", L"Backend", L"d3d11", b, 64);
        rows[R_RENDERER].sel = !_wcsicmp(b, L"classic") ? 1 : 0;
        if (rn[0] && _wcsicmp(rn, L"EE2K Renderer") && _wcsicmp(rn, REN_NAME)) { g_renderer_other = 1; rows[R_RENDERER].sel = -1; }
        rows[R_START].sel = ini_int(L"Launcher", L"OpenWithGame", 1) ? 1 : 0;
        rows[R_DISPLAY].sel = ini_int(L"Renderer", L"Window", 0) ? 1 : 0;       /* 3.6 */
        path(p, L"DDraw.dll");
        g_have_dgv = exists(p);
        if (!g_have_dgv) rows[R_RENDERER].disabled_mask |= 2;
    }
    /* graphics */
    int aa = ini_int(L"Renderer", L"AntiAliasing", 4);
    rows[R_AA].sel = aa >= 8 ? 3 : aa >= 4 ? 2 : aa >= 2 ? 1 : 0;
    int sh = ini_int(L"Shadows", L"Enabled", 1), sm = ini_int(L"Shadows", L"MapSize", 2048);
    rows[R_SHADOWS].sel = !sh ? 0 : sm >= 4096 ? 2 : 1;
    rows[R_AO].sel = ini_int(L"Lighting", L"AmbientOcclusion", 1) ? 1 : 0;
    int world = ini_int(L"World", L"Enabled", 1);
    float ec = ini_float(L"World", L"EpochColour", 1.0f);
    int pl = ini_int(L"World", L"PixelLighting", 1);
    rows[R_WORLD].sel = world && (ec > 0.01f || pl) ? 1 : 0;
    rows[R_WATER].sel = world && ini_int(L"World", L"Water", 1) ? 1 : 0;
    ini_str(L"World", L"Weather", L"auto", b, 64);
    if (!_wcsicmp(b, L"snow")) rows[R_WEATHER].sel = world ? 2 : 0;
    else if (!_wcsicmp(b, L"rain")) rows[R_WEATHER].sel = world ? 3 : 0;
    else rows[R_WEATHER].sel = world && _wcsicmp(b, L"off") && wcscmp(b, L"0") ? 1 : 0;
    {
        wchar_t rules[MAX_PATH], act[MAX_PATH];
        path(rules, L"EE2K\\rules\\dbtechtree.dat");
        path(act, L"Data\\db\\dbtechtree.dat");
        if (!exists(rules)) { rows[R_ENGINEER].sel = 0; rows[R_ENGINEER].disabled_mask = 2; }
        else rows[R_ENGINEER].sel = exists(act) && same_file(rules, act) ? 1 : 0;
        rows[R_ENGINEER].initial = rows[R_ENGINEER].sel;
    }
    for (int k = 0; k < NCHIP; k++) chips[k].on = world && ini_float(L"World", chips[k].key, 1.0f) > 0.001f;
    g_neoee = neoee_found();
    detect_preset();
    {   /* the preset chosen last time (shown as "High, changed" when one setting differs) */
        wchar_t pb[16];
        ini_str(L"Launcher", L"Preset", L"", pb, 16);
        g_preset_base = rows[R_PRESET].sel;
        for (int q = 0; q < 4 && g_preset_base < 0; q++) if (!_wcsicmp(pb, preset_names[q])) g_preset_base = q;
    }
    /* the monitor and the game's resolution */
    DEVMODEW dm;
    memset(&dm, 0, sizeof dm);
    dm.dmSize = sizeof dm;
    int got = EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm);
    g_refresh = got && dm.dmDisplayFrequency > 1 ? (int)dm.dmDisplayFrequency : 60;
    g_mon_w = got ? (int)dm.dmPelsWidth : 0; g_mon_h = got ? (int)dm.dmPelsHeight : 0;
    g_resw = 2560; g_resh = 1440;
    HKEY k;
    if (!RegOpenKeyExW(HKEY_CURRENT_USER, gkey(), 0, KEY_READ, &k)) {
        DWORD v, n = sizeof v;
        if (!RegQueryValueExW(k, L"Game Window Width", NULL, NULL, (BYTE *)&v, &n)) g_resw = (int)v;
        n = sizeof v;
        if (!RegQueryValueExW(k, L"Game Window Height", NULL, NULL, (BYTE *)&v, &n)) g_resh = (int)v;
        RegCloseKey(k);
    }
    g_scr_w = g_resw; g_scr_h = g_resh;
    rows[R_SCREEN].sel = -1;
    for (int i = 0; i < 4; i++) {
        if (scr_vals[i][0] == g_resw && scr_vals[i][1] == g_resh) rows[R_SCREEN].sel = i;
        if (!screen_set(i, 100, NULL)) rows[R_SCREEN].disabled_mask |= 1 << i;
    }
    for (int r = 0; r < NROWS; r++) rows[r].initial = rows[r].sel;
}

/* ------------------------------------------------------------------ settings: write */
static int copy_set(const wchar_t *from_dir, const wchar_t *to_dir, const wchar_t *pattern)
{
    wchar_t q[MAX_PATH], a[MAX_PATH], b[MAX_PATH];
    _snwprintf(q, MAX_PATH, L"%s\\%s", from_dir, pattern);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(q, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int n = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        _snwprintf(a, MAX_PATH, L"%s\\%s", from_dir, fd.cFileName);
        _snwprintf(b, MAX_PATH, L"%s\\%s", to_dir, fd.cFileName);
        if (CopyFileW(a, b, FALSE)) n++;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}

/* 3.5: a game in a protected folder (NeoEE's copy in Program Files): the normal user may not change files
   there, so the settings could not be saved. Setup sets the permissions; when they are missing (a game
   installed before 3.5, or moved), the launcher asks once and sets them itself with administrator rights:
   signed-in users may change Re-Vision's settings file, its log, the game's Data folder and EE2K-backup -
   like NeoEE's own Setup does for its Data, Users and settings files. Never the game's program files. */
static int can_write(const wchar_t *p)
{
    HANDLE h = CreateFileW(p, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return GetLastError() != ERROR_ACCESS_DENIED;
    CloseHandle(h);
    return 1;
}
static int grant_write(void)
{
    static wchar_t args[4 * MAX_PATH + 512];
    _snwprintf(args, sizeof args / sizeof args[0],
               L"/c icacls \"%s\\ee2k_renderer.ini\" /grant *S-1-5-11:(M) /C /Q"
               L" & icacls \"%s\\ee2k_renderer.log\" /grant *S-1-5-11:(M) /C /Q"
               L" & icacls \"%s\\Data\" /grant *S-1-5-11:(OI)(CI)(M) /T /C /Q"
               L" & icacls \"%s\\EE2K-backup\" /grant *S-1-5-11:(OI)(CI)(M) /T /C /Q", g_dir, g_dir, g_dir, g_dir);
    SHELLEXECUTEINFOW se;
    memset(&se, 0, sizeof se);
    se.cbSize = sizeof se;
    se.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    se.hwnd = g_wnd;
    se.lpVerb = L"runas";
    se.lpFile = L"cmd.exe";
    se.lpParameters = args;
    se.nShow = SW_HIDE;
    if (!ShellExecuteExW(&se) || !se.hProcess) return 0;  /* declined */
    SetCursor(LoadCursor(NULL, IDC_WAIT));
    WaitForSingleObject(se.hProcess, 180000);
    CloseHandle(se.hProcess);
    SetCursor(LoadCursor(NULL, IDC_ARROW));
    return can_write(g_ini);
}
static int ensure_writable(void)
{
    if (can_write(g_ini)) return 1;
    if (MessageBoxW(g_wnd, L"Windows does not let Re-Vision save its settings here: the game is in a protected folder "
                    L"(such as Program Files, where NeoEE installs).\r\n\r\nAllow it? Windows asks for administrator "
                    L"permission once. After that you can change your settings like NeoEE's own - the game's program "
                    L"files stay protected.", APP, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
    if (grant_write()) return 1;
    MessageBoxW(g_wnd, L"The settings still cannot be saved. Run Re-Vision Setup again: it sets the permissions.", APP, MB_ICONWARNING);
    return 0;
}

/* the game itself (no manifest: Windows "virtualizes" it) wrote its settings (F12) to the VirtualStore while
   the folder was read-only: the newer copy comes back to the game folder, then the VirtualStore copy goes */
static void virtualstore_merge(void)
{
    wchar_t la[MAX_PATH], vs[2 * MAX_PATH];
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", la, MAX_PATH) || wcslen(g_dir) < 3 || g_dir[1] != L':') return;
    if (!can_write(g_ini)) return;
    static const wchar_t *files[2] = { L"ee2k_renderer.ini", L"ee2k_renderer.log" };
    for (int i = 0; i < 2; i++) {
        _snwprintf(vs, sizeof vs / sizeof vs[0], L"%s\\VirtualStore%s\\%s", la, g_dir + 2, files[i]);
        WIN32_FILE_ATTRIBUTE_DATA a, b;
        if (!GetFileAttributesExW(vs, GetFileExInfoStandard, &a)) continue;
        wchar_t real[MAX_PATH];
        path(real, files[i]);
        if (i == 0 && (!GetFileAttributesExW(real, GetFileExInfoStandard, &b) || CompareFileTime(&a.ftLastWriteTime, &b.ftLastWriteTime) > 0))
            CopyFileW(vs, real, FALSE);
        DeleteFileW(vs);
    }
}

static int save_state(void)
{
    wchar_t p[MAX_PATH], from[MAX_PATH], to[MAX_PATH];
    if (!ensure_writable()) return 0;
    if (g_restore) {                          /* start again from the shipped settings file */
        path(from, L"EE2K\\ee2k_renderer.default.ini");
        if (exists(from)) CopyFileW(from, g_ini, FALSE);
    }
    ini_load();
    ini_seti(L"Launcher", L"OpenWithGame", rows[R_START].sel);
    ini_seti(L"Renderer", L"Window", rows[R_DISPLAY].sel);                    /* 3.6 */
    if (rows[R_PRESET].sel >= 0) g_preset_base = rows[R_PRESET].sel;
    ini_set(L"Launcher", L"Preset", g_preset_base >= 0 ? preset_names[g_preset_base] : L"custom");
    /* screen size (3.1): the game's resolution, and the interface data made for it */
    int scr = rows[R_SCREEN].sel;
    if (scr >= 0) {
        HKEY k;
        if (!RegCreateKeyExW(HKEY_CURRENT_USER, gkey(), 0, NULL, 0, KEY_WRITE, NULL, &k, NULL)) {
            DWORD w = (DWORD)scr_vals[scr][0], h = (DWORD)scr_vals[scr][1];
            RegSetValueExW(k, L"Game Window Width", 0, REG_DWORD, (const BYTE *)&w, sizeof w);
            RegSetValueExW(k, L"Game Window Height", 0, REG_DWORD, (const BYTE *)&h, sizeof h);
            RegCloseKey(k);
        }
    }
    /* HUD size */
    int hud = hud_vals[rows[R_HUD].sel >= 0 ? rows[R_HUD].sel : 0];
    path(to, L"Data\\db");
    if (screen_set(scr >= 0 ? scr : (g_scr_w == 2560 && g_scr_h == 1440 ? 1 : -1), hud, from) || screen_set(1, hud, from)) {
        {
            if (copy_set(from, to, L"dbui*.dat") < 3) {
                MessageBoxW(g_wnd, L"Could not change the HUD size: the files in Data\\db could not be replaced "
                            L"(is the game still running?).", APP, MB_ICONWARNING);
                return 0;
            }
            neoee_ui_rules();
            path(p, L"EE2K-backup\\hudsize.txt");
            FILE *f = _wfopen(p, L"wb");
            if (f) { fprintf(f, "%d\r\n", hud); fclose(f); }
        }
    }
    /* frame rate */
    int fs = rows[R_FPS].sel;
    if (fs >= 0) ini_seti(L"Renderer", L"FrameRateLimit", fps_vals[fs]);
    else if (g_keep_fps >= 0) ini_seti(L"Renderer", L"FrameRateLimit", g_keep_fps);
    ini_set(L"Renderer", L"VSync", rows[R_VSYNC].sel ? L"on" : L"off");
    ini_seti(L"Renderer", L"FrameRateCounter", rows[R_COUNTER].sel);
    /* graphics */
    static const int aa[4] = { 0, 2, 4, 8 };
    ini_seti(L"Renderer", L"AntiAliasing", aa[rows[R_AA].sel]);
    ini_seti(L"Shadows", L"Enabled", rows[R_SHADOWS].sel > 0);
    if (rows[R_SHADOWS].sel > 0) {
        ini_seti(L"Shadows", L"MapSize", rows[R_SHADOWS].sel == 2 ? 4096 : 2048);
        ini_seti(L"Shadows", L"Soft", rows[R_SHADOWS].sel == 2 ? 2 : 1);
    }
    ini_seti(L"Lighting", L"AmbientOcclusion", rows[R_AO].sel);
    int wl = rows[R_WORLD].sel, wa = rows[R_WATER].sel, we = rows[R_WEATHER].sel;
    int any_chip = 0;
    for (int k = 0; k < NCHIP; k++) any_chip |= chips[k].on;
    ini_seti(L"World", L"Enabled", wl || wa || we || any_chip);
    if (wl) {
        if (ini_float(L"World", L"EpochColour", 1.0f) <= 0.01f) ini_set(L"World", L"EpochColour", L"1.0");
        if (ini_float(L"World", L"Bloom", 0.35f) <= 0.001f) ini_set(L"World", L"Bloom", L"0.35");
        if (ini_float(L"World", L"Haze", 1.0f) <= 0.001f) ini_set(L"World", L"Haze", L"1.0");
        ini_seti(L"World", L"PixelLighting", 1);
    } else {
        ini_set(L"World", L"EpochColour", L"0"); ini_set(L"World", L"Bloom", L"0"); ini_set(L"World", L"Haze", L"0");
        ini_seti(L"World", L"PixelLighting", 0);
    }
    ini_seti(L"World", L"Water", wa);
    for (int k = 0; k < NCHIP; k++) {         /* a strength other than 0 or 1 set in the file is kept while on */
        if (!chips[k].on) ini_set(L"World", chips[k].key, L"0");
        else if (ini_float(L"World", chips[k].key, 1.0f) <= 0.001f) ini_set(L"World", chips[k].key, L"1");
    }
    {
        static const wchar_t *wn[4] = { L"off", L"auto", L"snow", L"rain" };
        ini_set(L"World", L"Weather", wn[we >= 0 && we < 4 ? we : 1]);
    }
    {   /* texture filtering follows the preset */
        int ps = rows[R_PRESET].sel;
        if (ps == 0) ini_seti(L"Textures", L"Anisotropy", 4);
        else if (ps >= 1) ini_seti(L"Textures", L"Anisotropy", ps == 1 ? 8 : 16);
    }
    {   /* 3.5: the Engineer rules */
        wchar_t rules[MAX_PATH], act[MAX_PATH];
        path(rules, L"EE2K\\rules\\dbtechtree.dat");
        path(act, L"Data\\db\\dbtechtree.dat");
        if (exists(rules)) {
            if (rows[R_ENGINEER].sel == 1) { if (!exists(act) || !same_file(rules, act)) CopyFileW(rules, act, FALSE); }
            else if (exists(act) && same_file(rules, act)) DeleteFileW(act);
        }
    }
    /* renderer */
    if (rows[R_RENDERER].sel >= 0) {
        int classic = rows[R_RENDERER].sel == 1;
        ini_set(L"Renderer", L"Backend", classic ? L"classic" : L"d3d11");
        HKEY k;
        if (!RegCreateKeyExW(HKEY_CURRENT_USER, gkey(), 0, NULL, 0, KEY_WRITE, NULL, &k, NULL)) {
            const wchar_t *v = REN_NAME;
            RegSetValueExW(k, L"Rasterizer Name", 0, REG_SZ, (const BYTE *)v, (DWORD)((wcslen(v) + 1) * sizeof(wchar_t)));
            RegCloseKey(k);
        }
        /* the Civilization Builder's lists: dark for DirectX 11 (it draws dark text light), light otherwise */
        _snwprintf(from, MAX_PATH, L"%s\\EE2K\\civ\\%s", g_dir, classic ? L"light" : L"dark");
        path(to, L"Data\\Textures");
        if (exists(from)) copy_set(from, to, L"ee2k_civbuilder_back_*.sst");
    }
    if (!ini_save()) {
        MessageBoxW(g_wnd, L"Could not save ee2k_renderer.ini (is it read-only, or is the game in a protected folder? "
                    L"Run Re-Vision Setup again to fix the permissions).", APP, MB_ICONWARNING);
        return 0;
    }
    return 1;
}


/* ------------------------------------------------------------------ 3.4: NeoEE */
/* 3.5: NeoEE is its own copy of the game (its Setup installs Empire Earth again, in "Neo Empire Earth").
   Its Empire Earth.exe is the same game with the code at the same addresses; it keeps its settings
   under Software\Neo\Empire Earth (the text at 0x8a9da0) and brings its own changes to the menus'
   files. g_game_neo: the game in this folder is NeoEE's. */
#include "neoee_ui.h"
static int g_game_neo = -1;
static int game_is_neoee(void)
{
    if (g_game_neo >= 0) return g_game_neo;
    g_game_neo = 0;
    wchar_t p[MAX_PATH];
    path(p, L"Empire Earth.exe");
    HANDLE f = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    BYTE hdr[4096];
    DWORD got = 0;
    if (ReadFile(f, hdr, sizeof hdr, &got, NULL) && got == sizeof hdr && hdr[0] == 'M' && hdr[1] == 'Z') {
        DWORD pe = *(DWORD *)(hdr + 0x3c);
        if (pe < sizeof hdr - 0x200 && !memcmp(hdr + pe, "PE\0\0", 4)) {
            IMAGE_FILE_HEADER *fh = (IMAGE_FILE_HEADER *)(hdr + pe + 4);
            IMAGE_SECTION_HEADER *sec = (IMAGE_SECTION_HEADER *)(hdr + pe + 24 + fh->SizeOfOptionalHeader);
            DWORD rva = 0x8a9da0 - 0x400000;
            for (int i = 0; i < fh->NumberOfSections && (BYTE *)(sec + i + 1) <= hdr + sizeof hdr; i++)
                if (rva >= sec[i].VirtualAddress && rva + 32 <= sec[i].VirtualAddress + sec[i].SizeOfRawData) {
                    char t[32] = "";
                    SetFilePointer(f, (LONG)(sec[i].PointerToRawData + rva - sec[i].VirtualAddress), NULL, FILE_BEGIN);
                    if (ReadFile(f, t, 31, &got, NULL) && !strcmp(t, "Software\\Neo\\Empire Earth")) g_game_neo = 1;
                    break;
                }
        }
    }
    CloseHandle(f);
    return g_game_neo;
}
static const wchar_t *gkey(void)
{
    if (g_aoc) return g_kind == K_NEOAOC ? L"Software\\Neo\\Art of Conquest" : L"Software\\SSSI\\Art of Conquest";
    return game_is_neoee() ? L"Software\\Neo\\Empire Earth" : L"Software\\SSSI\\Empire Earth";
}
/* NeoEE's rules for the diplomacy window (no tributes, no custom chat targets) on Re-Vision's menu file */
static void neoee_ui_rules(void)
{
    if (!game_is_neoee()) return;
    wchar_t p[MAX_PATH];
    path(p, L"Data\\db\\dbuicontrols.dat");
    FILE *f = _wfopen(p, L"r+b");
    if (!f) return;
    int n = 0, ok = fseek(f, 0, SEEK_END) == 0 && ftell(f) == 4 + (long)UIC_REC * UIC_N;
    for (size_t i = 0; ok && i < sizeof neo_ui_names / sizeof neo_ui_names[0]; i++) {     /* the right records? */
        char name[100];
        fseek(f, 4 + (long)neo_ui_names[i].rec * UIC_REC, SEEK_SET);
        if (fread(name, 1, sizeof name, f) != sizeof name || strncmp(name, neo_ui_names[i].name, sizeof name)) ok = 0;
    }
    for (size_t i = 0; ok && i < sizeof neo_ui / sizeof neo_ui[0]; i++) {
        DWORD v = 0;
        long at = 4 + (long)neo_ui[i].rec * UIC_REC + neo_ui[i].off;
        fseek(f, at, SEEK_SET);
        if (fread(&v, 4, 1, f) == 1 && v != neo_ui[i].v) { fseek(f, at, SEEK_SET); fwrite(&neo_ui[i].v, 4, 1, f); n++; }
    }
    fclose(f);
    (void)n;
}
/* NeoEE (neoee.net) brings back the game's online lobby (Multiplayer > Internet). Its installer
   keeps its settings under Software\Neo\Empire Earth and adds NeoEE.cfg / _wonkver.pub. */
static int neoee_found(void)                 /* 1 this game is NeoEE's, 2 NeoEE is installed in another folder */
{
    if (game_is_neoee()) return 1;
    HKEY k;
    if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Neo\\Empire Earth", 0, KEY_READ, &k)) { RegCloseKey(k); return 2; }
    if (!RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"Software\\Neo\\Empire Earth", 0, KEY_READ | KEY_WOW64_32KEY, &k)) { RegCloseKey(k); return 2; }
    return 0;
}


/* ------------------------------------------------------------------ 3.9.9: the game picker */
/* Every copy has its own launcher next to its game (Setup and ee2k_aoc.ps1 put it there) and its own settings.
   Each launcher writes its folder to HKCU\Software\Re-Vision\Copies (EE, AoC, NeoEE, NeoAoC); the picker reads
   them, with the copies Setup registered in Windows' Apps list and the folders next to them (The Art of Conquest
   sits beside Empire Earth). Picking another copy saves these settings and opens that copy's launcher in the
   same place; HKCU\Software\Re-Vision "Last" is the copy picked last, which the shortcut opens next time. */
#define RV_KEY L"Software\\Re-Vision"
#define LAUNCHER_EXE L"Re-Vision Launcher.exe"
static const wchar_t *const kind_key[NK] = { L"EE", L"AoC", L"NeoEE", L"NeoAoC" };
static const wchar_t *const kind_name[NK] = { L"Empire Earth", L"The Art of Conquest", L"Empire Earth", L"The Art of Conquest" };
static const wchar_t *const kind_src[NK] = { L"GOG / Gold", L"GOG / Gold", L"NeoEE \x00b7 online", L"NeoEE" };
static wchar_t g_cp[NK][MAX_PATH];  /* the folder of each copy found, or "" */
static int g_cp_rv[NK];             /* its launcher is there (Re-Vision installed) */
static int row_hidden(int r) { return g_aoc && (r == R_SCREEN || r == R_HUD || r == R_ENGINEER); }
static int folder_kind(const wchar_t *d)
{
    wchar_t p[MAX_PATH];
    if (!d || !d[0]) return -1;
    _snwprintf(p, MAX_PATH, L"%s\\neoee.dll", d); p[MAX_PATH - 1] = 0;
    int neo = exists(p);
    _snwprintf(p, MAX_PATH, L"%s\\Empire Earth.exe", d); p[MAX_PATH - 1] = 0;
    if (exists(p)) return neo ? K_NEO : K_EE;
    _snwprintf(p, MAX_PATH, L"%s\\EE-AOC.exe", d); p[MAX_PATH - 1] = 0;
    if (exists(p)) return neo ? K_NEOAOC : K_AOC;
    return -1;
}
static void cp_offer(const wchar_t *d)
{
    int k = folder_kind(d);
    if (k < 0 || g_cp[k][0]) return;
    wcsncpy(g_cp[k], d, MAX_PATH - 1); g_cp[k][MAX_PATH - 1] = 0;
    size_t n = wcslen(g_cp[k]);
    while (n > 3 && g_cp[k][n - 1] == L'\\') g_cp[k][--n] = 0;
}
static void cp_neighbours(const wchar_t *d)
{
    static const wchar_t *const next[3] = { L"Empire Earth - The Art of Conquest", L"The Art of Conquest", L"Empire Earth" };
    wchar_t up[MAX_PATH], q[MAX_PATH];
    wcsncpy(up, d, MAX_PATH - 1); up[MAX_PATH - 1] = 0;
    wchar_t *s = wcsrchr(up, L'\\');
    if (!s || s == up) return;
    *s = 0;
    for (int i = 0; i < 3; i++) { _snwprintf(q, MAX_PATH, L"%s\\%s", up, next[i]); q[MAX_PATH - 1] = 0; cp_offer(q); }
}
static void reg_str(HKEY root, const wchar_t *key, const wchar_t *name, wchar_t *out, DWORD n, REGSAM extra)
{
    HKEY k;
    out[0] = 0;
    if (RegOpenKeyExW(root, key, 0, KEY_READ | extra, &k)) return;
    DWORD t = 0, sz = (n - 1) * sizeof(wchar_t);
    if (RegQueryValueExW(k, name, NULL, &t, (BYTE *)out, &sz) || (t != REG_SZ && t != REG_EXPAND_SZ)) out[0] = 0;
    else out[sz / sizeof(wchar_t) < n ? sz / sizeof(wchar_t) : n - 1] = 0;
    RegCloseKey(k);
}
static void copies_scan(void)
{
    wchar_t v[MAX_PATH];
    memset(g_cp, 0, sizeof g_cp);
    wcsncpy(g_cp[g_kind], g_dir, MAX_PATH - 1);
    HKEY k;
    if (!RegCreateKeyExW(HKEY_CURRENT_USER, RV_KEY L"\\Copies", 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &k, NULL)) {
        RegSetValueExW(k, kind_key[g_kind], 0, REG_SZ, (const BYTE *)g_dir, (DWORD)((wcslen(g_dir) + 1) * sizeof(wchar_t)));
        RegCloseKey(k);
    }
    for (int i = 0; i < NK; i++) {
        if (i == g_kind) continue;
        reg_str(HKEY_CURRENT_USER, RV_KEY L"\\Copies", kind_key[i], v, MAX_PATH, 0);
        if (folder_kind(v) == i) cp_offer(v);
    }
    /* the copies Setup installed into (Windows Settings > Apps) */
    static const wchar_t *const apps[2] = { L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\EmpireEarthReVision",
                                            L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\EmpireEarthReVisionNeoEE" };
    for (int i = 0; i < 2; i++) {
        reg_str(HKEY_LOCAL_MACHINE, apps[i], L"InstallLocation", v, MAX_PATH, KEY_WOW64_32KEY);
        cp_offer(v);
    }
    /* NeoEE's usual folders */
    static const wchar_t *const neo[4] = { L"%ProgramFiles(x86)%\\Neo Empire Earth\\Empire Earth", L"%ProgramFiles%\\Neo Empire Earth\\Empire Earth",
                                           L"C:\\Neo Empire Earth\\Empire Earth", L"D:\\Neo Empire Earth\\Empire Earth" };
    for (int i = 0; i < 4 && !g_cp[K_NEO][0]; i++) {
        if (ExpandEnvironmentStringsW(neo[i], v, MAX_PATH) && !wcschr(v, L'%')) cp_offer(v);
    }
    /* The Art of Conquest next to Empire Earth (and the other way round) */
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < NK; i++) if (g_cp[i][0]) cp_neighbours(g_cp[i]);
    for (int i = 0; i < NK; i++) {
        g_cp_rv[i] = 0;
        if (!g_cp[i][0]) continue;
        _snwprintf(v, MAX_PATH, L"%s\\" LAUNCHER_EXE, g_cp[i]); v[MAX_PATH - 1] = 0;
        g_cp_rv[i] = exists(v);
    }
    g_cp_rv[g_kind] = 1;
}
static void last_set(int kind)
{
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, RV_KEY, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL)) return;
    RegSetValueExW(k, L"Last", 0, REG_SZ, (const BYTE *)kind_key[kind], (DWORD)((wcslen(kind_key[kind]) + 1) * sizeof(wchar_t)));
    RegCloseKey(k);
}
static int last_get(void)
{
    wchar_t v[32];
    reg_str(HKEY_CURRENT_USER, RV_KEY, L"Last", v, 32, 0);
    for (int i = 0; i < NK; i++) if (!_wcsicmp(v, kind_key[i])) return i;
    return -1;
}
/* start the launcher of copy k (at x, y: where this window is), 1 when it started */
static int copies_open(int k, int at, int x, int y)
{
    wchar_t exe[MAX_PATH], cmd[MAX_PATH + 64];
    _snwprintf(exe, MAX_PATH, L"%s\\" LAUNCHER_EXE, g_cp[k]); exe[MAX_PATH - 1] = 0;
    if (at) _snwprintf(cmd, MAX_PATH + 64, L"\"%s\" --here --at %d %d", exe, x, y);
    else _snwprintf(cmd, MAX_PATH + 64, L"\"%s\" --here", exe);
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    AllowSetForegroundWindow(ASFW_ANY);
    if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, g_cp[k], &si, &pi)) return 0;
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return 1;
}
static void copies_click(int k)
{
    if (k < 0 || k >= NK || k == g_kind || g_from_game) return;
    if (!g_cp[k][0]) {
        if (k == K_NEO) ShellExecuteW(g_wnd, L"open", L"https://www.neoee.net/", NULL, NULL, SW_SHOWNORMAL);
        return;
    }
    if (!g_cp_rv[k]) {
        _snwprintf(g_status, 256, L"Re-Vision is not installed in that copy yet: run Re-Vision Setup, it installs into every copy.");
        InvalidateRect(g_wnd, NULL, FALSE);
        return;
    }
    if (!save_state()) return;                  /* this copy's settings are kept */
    RECT r;
    GetWindowRect(g_wnd, &r);
    if (!copies_open(k, 1, r.left, r.top)) {
        _snwprintf(g_status, 256, L"Could not open the launcher of that copy (error %lu).", GetLastError());
        InvalidateRect(g_wnd, NULL, FALSE);
        return;
    }
    last_set(k);
    DestroyWindow(g_wnd);
}
static void copies_paint(void)
{
    for (int k = 0; k < NK; k++) {
        float x, y, w, h;
        btn_rect(20 + k, &x, &y, &w, &h);
        int sel = k == g_kind, found = g_cp[k][0] != 0, rv = found && g_cp_rv[k];
        int ph = g_hover_btn == 20 + k && !sel && !g_from_game;
        DWORD fill = sel ? 0x1c3a5a : (ph ? 0x13263f : 0x0c1729);
        DWORD line = sel ? 0xf0c16a : (ph ? 0x4a9aa6 : (rv ? 0x2a4560 : 0x1e2c3e));
        round_rect(x, y, w, h, 8, fill, sel ? 245 : 225, line, 255, sel ? 2.0f : 1.0f);
        DWORD nc = sel ? 0xffffff : (rv ? (ph ? 0xffffff : 0xd5deea) : 0x6a7a8e);
        text(f_pillb, nc, x + 12, y + 6, w - 20, 20, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, kind_name[k]);
        text(f_small, rv ? 0x5dc8d2 : 0x52627a, x + 12, y + 28, w - 24, 18, DT_LEFT | DT_SINGLELINE, kind_src[k]);
        const wchar_t *st = !found ? L"not found" : !rv ? L"no Re-Vision" : (k == K_AOC || k == K_NEOAOC) ? L"graphics" : L"Re-Vision";
        DWORD sc = !found || !rv ? 0x52627a : (k == K_AOC || k == K_NEOAOC) ? 0x8a9ab0 : 0x7cf0a0;
        text(f_small, sc, x + 12, y + 28, w - 24, 18, DT_RIGHT | DT_SINGLELINE, st);
        if (sel) round_rect(x + w - 15, y + 9, 7, 7, 3.5f, 0xf0c16a, 255, 0, 0, 0);    /* the copy shown */
    }
}
static void copies_hint(int k, wchar_t *h, int n)
{
    int aoc = k == K_AOC || k == K_NEOAOC;
    if (k == g_kind)
        _snwprintf(h, n, L"The copy these settings are for (%s, %s): Play starts it. Click another copy to switch - the "
                   L"settings of each copy are kept, and the desktop shortcut opens the copy you picked last.", kind_name[k], kind_src[k]);
    else if (g_from_game)
        _snwprintf(h, n, L"The game is waiting for these settings, so the copy can't be changed now. To play another copy, "
                   L"close this one and open the launcher from the desktop shortcut.");
    else if (!g_cp[k][0] && k == K_NEO)
        _snwprintf(h, n, L"NeoEE (neoee.net) brings back the game's online lobby, so players find each other without typing "
                   L"an IP address. Click to open its website; install it, then run Re-Vision Setup again.");
    else if (!g_cp[k][0])
        _snwprintf(h, n, aoc ? L"The Art of Conquest was not found next to this Empire Earth. If it is somewhere else, run "
                   L"Re-Vision Setup and choose its folder." : L"This copy of Empire Earth was not found on this PC. If it is "
                   L"installed, run Re-Vision Setup and choose its folder.");
    else if (!g_cp_rv[k])
        _snwprintf(h, n, L"Found in %s, without Re-Vision. Run Re-Vision Setup again: it installs into every copy it finds.", g_cp[k]);
    else if (aoc)
        _snwprintf(h, n, L"Switch to The Art of Conquest (%s): it gets the Re-Vision graphics (anti-aliasing, shadows, "
                   L"water, weather, F12). Play then starts EE-AOC.exe. These settings are saved first.", kind_src[k]);
    else
        _snwprintf(h, n, L"Switch to Empire Earth (%s), in %s. Its own settings open here; Play then starts that copy. "
                   L"These settings are saved first.", kind_src[k], g_cp[k]);
}

/* ------------------------------------------------------------------ 3.4: "Age" instead of "Epoch" */
/* The game reads all of its text from Language.dll once, at its very start, so the change is made
   in the file: every string block with "Epoch" in it is rewritten ("Epoch Bronze" -> "Bronze Age",
   "Starting Epoch" -> "Starting Age", "Epochs" -> "Ages"). The file as it was is kept as
   EE2K-backup\Language.dll.original (also when NeoEE or a language pack brings its own Language.dll:
   that one is then the original) and comes back with [Text] AgeNotEpoch=0 or the uninstaller.
   While the game runs the DLL is in use: the new file takes its place by renaming, which Windows
   allows for a loaded DLL, and the game shows it from its next start. */
static int age_rename(const wchar_t *s, wchar_t *o, int max)
{
    if (wcsncmp(s, L"Epoch ", 6)) return 0;
    const wchar_t *name = s + 6;
    if (!*name || !iswupper(*name)) return 0;
    const wchar_t *dash = wcsstr(name, L" - ");
    int nl = dash ? (int)(dash - name) : (int)wcslen(name);
    if (nl > 24) return 0;
    for (int i = 0; i < nl; i++) if (!iswalpha(name[i]) && name[i] != L' ') return 0;
    _snwprintf(o, max, L"%.*ls Age%ls", nl, name, dash ? dash : L"");
    o[max - 1] = 0;
    return 1;
}
static void age_replace(wchar_t *s, int max, const wchar_t *from, const wchar_t *to)
{
    size_t fl = wcslen(from), tl = wcslen(to);
    for (wchar_t *p = s; (p = wcsstr(p, from)); ) {
        if (p > s && iswalpha(p[-1])) { p += fl; continue; }
        size_t rest = wcslen(p + fl);
        if ((size_t)(p - s) + tl + rest + 1 > (size_t)max) return;
        memmove(p + tl, p + fl, (rest + 1) * sizeof(wchar_t));
        memcpy(p, to, tl * sizeof(wchar_t));
        p += tl;
    }
}
static int age_text(const wchar_t *in, int len, wchar_t *out, int max)
{
    wchar_t s[1024];
    if (len >= 1024 || len >= max) return 0;
    memcpy(s, in, len * sizeof(wchar_t));
    s[len] = 0;
    if (!wcsstr(s, L"Epoch") && !wcsstr(s, L"EPOCH") && !wcsstr(s, L"epoch")) return 0;
    if (!age_rename(s, out, max)) wcscpy(out, s);
    age_replace(out, max, L"Epochs", L"Ages");   age_replace(out, max, L"Epoch", L"Age");
    age_replace(out, max, L"EPOCHS", L"AGES");   age_replace(out, max, L"EPOCH", L"AGE");
    age_replace(out, max, L"epochs", L"ages");   age_replace(out, max, L"epoch", L"age");
    return wcscmp(out, s) != 0;
}
/* one string block (16 strings) rewritten; returns the new size, 0 when nothing changes */
static DWORD age_block(const BYTE *data, DWORD size, WORD *out, DWORD outmax)
{
    const WORD *p = (const WORD *)data, *end = (const WORD *)(data + size);
    WORD *q = out;
    int changed = 0;
    for (int i = 0; i < 16; i++) {
        if (p >= end) return 0;
        int len = *p;
        if (p + 1 + len > end || (DWORD)(q - out) + 1 + len + 64 > outmax) return 0;
        wchar_t nt[1024];
        if (len && age_text((const wchar_t *)(p + 1), len, nt, 1024)) {
            int nl = (int)wcslen(nt);
            *q++ = (WORD)nl; memcpy(q, nt, nl * 2); q += nl; changed++;
        } else {
            *q++ = (WORD)len; memcpy(q, p + 1, len * 2); q += len;
        }
        p += 1 + len;
    }
    return changed ? (DWORD)((BYTE *)q - (BYTE *)out) : 0;
}
typedef struct { WORD id, lang; DWORD size; WORD *data; } AgeBlock;
static AgeBlock g_ab[512];
static int g_nab;
static BOOL CALLBACK age_lang_cb(HMODULE m, LPCWSTR type, LPCWSTR name, WORD lang, LONG_PTR arg)
{
    (void)type; (void)arg;
    HRSRC r = FindResourceExW(m, (LPCWSTR)RT_STRING, name, lang);
    HGLOBAL g = r ? LoadResource(m, r) : NULL;
    const BYTE *d = g ? LockResource(g) : NULL;
    DWORD sz = r ? SizeofResource(m, r) : 0;
    if (!d || !sz || g_nab >= 512) return TRUE;
    WORD *nb = malloc(sz + 4096);
    DWORD ns = nb ? age_block(d, sz, nb, (sz + 4096) / 2) : 0;
    if (!ns) { free(nb); return TRUE; }
    g_ab[g_nab].id = (WORD)(ULONG_PTR)name; g_ab[g_nab].lang = lang; g_ab[g_nab].size = ns; g_ab[g_nab].data = nb;
    g_nab++;
    return TRUE;
}
static BOOL CALLBACK age_name_cb(HMODULE m, LPCWSTR type, LPWSTR name, LONG_PTR arg)
{
    if (IS_INTRESOURCE(name)) EnumResourceLanguagesW(m, type, name, age_lang_cb, arg);
    return TRUE;
}

/* the multiplayer room (the WON lobby) has its own text files, Data\WONLobby Resources\*.cfg:
   only the quoted texts are changed ("Starting Epoch" -> "Starting Age"), never the names the
   files use for their controls (StartingEpochLabel stays). Originals: EE2K-backup\lobby\ */
static int age_quoted(char *t, size_t *n, size_t cap)
{
    int changed = 0, inq = 0;
    for (size_t i = 0; i < *n; i++) {
        if (t[i] == '\n') { inq = 0; continue; }
        if (t[i] == '"') { inq = !inq; continue; }
        if (!inq) continue;
        static const char *from[6] = { "Epochs", "Epoch", "EPOCHS", "EPOCH", "epochs", "epoch" };
        static const char *to[6] = { "Ages", "Age", "AGES", "AGE", "ages", "age" };
        for (int k = 0; k < 6; k++) {
            size_t fl = strlen(from[k]), tl = strlen(to[k]);
            if (i + fl <= *n && !memcmp(t + i, from[k], fl) && (i == 0 || !isalpha((unsigned char)t[i - 1]))) {
                if (*n - fl + tl > cap) return changed;
                memmove(t + i + tl, t + i + fl, *n - i - fl);
                memcpy(t + i, to[k], tl);
                *n = *n - fl + tl;
                i += tl - 1;
                changed++;
                break;
            }
        }
    }
    return changed;
}
static int age_lobby_files(int on)
{
    wchar_t dir[MAX_PATH], pat[MAX_PATH], bdir[MAX_PATH];
    path(dir, L"Data\\WONLobby Resources");
    path(bdir, L"EE2K-backup\\lobby");
    _snwprintf(pat, MAX_PATH, L"%s\\*.cfg", dir);
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW(pat, &fd);
    if (f == INVALID_HANDLE_VALUE) return 0;
    int files = 0;
    do {
        wchar_t fp[MAX_PATH], bp[MAX_PATH];
        _snwprintf(fp, MAX_PATH, L"%s\\%s", dir, fd.cFileName);
        _snwprintf(bp, MAX_PATH, L"%s\\%s", bdir, fd.cFileName);
        FILE *in = _wfopen(fp, L"rb");
        if (!in) continue;
        fseek(in, 0, SEEK_END); long n = ftell(in); fseek(in, 0, SEEK_SET);
        if (n <= 0 || n > 4 * 1024 * 1024) { fclose(in); continue; }
        size_t cap = (size_t)n + 1024, len = (size_t)n;
        char *t = malloc(cap);
        if (!t) { fclose(in); continue; }
        len = fread(t, 1, len, in);
        fclose(in);
        size_t len2 = len;
        char *copy = malloc(cap);
        if (copy) memcpy(copy, t, len);
        int ch = copy ? age_quoted(copy, &len2, cap) : 0;
        if (on && ch) {
            wchar_t bk[MAX_PATH];
            path(bk, L"EE2K-backup");
            CreateDirectoryW(bk, NULL);
            CreateDirectoryW(bdir, NULL);
            CopyFileW(fp, bp, FALSE);                  /* the text as it was (the game's, or NeoEE's) */
            FILE *o = _wfopen(fp, L"wb");
            if (o) { fwrite(copy, 1, len2, o); fclose(o); files++; }
        } else if (!on && !ch && exists(bp)) {
            if (CopyFileW(bp, fp, FALSE)) { DeleteFileW(bp); files++; }
        }
        free(copy); free(t);
    } while (FindNextFileW(f, &fd));
    FindClose(f);
    return files;
}

/* 1 = changed now, 0 = nothing to change, -1 = failed */
static int age_text_file(int on)
{
    wchar_t dll[MAX_PATH], bak[MAX_PATH], tmp[MAX_PATH], old[MAX_PATH];
    path(dll, L"Language.dll");
    path(bak, L"EE2K-backup\\Language.dll.original");
    path(tmp, L"Language.dll.rv-new");
    path(old, L"Language.dll.rv-old");
    DeleteFileW(old);                                   /* left from a run while the game was running */
    if (!exists(dll)) return 0;
    if (!on) {                                          /* back to the original text */
        HMODULE m = LoadLibraryExW(dll, NULL, LOAD_LIBRARY_AS_DATAFILE);
        g_nab = 0;
        if (m) { EnumResourceNamesW(m, (LPCWSTR)RT_STRING, age_name_cb, 0); FreeLibrary(m); }
        int has_epoch = g_nab > 0;
        for (int i = 0; i < g_nab; i++) free(g_ab[i].data);
        g_nab = 0;
        if (has_epoch || !exists(bak)) return 0;
        if (!CopyFileW(bak, tmp, FALSE)) return -1;
    } else {
        HMODULE m = LoadLibraryExW(dll, NULL, LOAD_LIBRARY_AS_DATAFILE);
        if (!m) return -1;
        g_nab = 0;
        EnumResourceNamesW(m, (LPCWSTR)RT_STRING, age_name_cb, 0);
        FreeLibrary(m);
        if (!g_nab) return 0;
        wchar_t bdir[MAX_PATH];
        path(bdir, L"EE2K-backup");
        CreateDirectoryW(bdir, NULL);
        int ok = CopyFileW(dll, bak, FALSE) && CopyFileW(dll, tmp, FALSE);
        HANDLE u = ok ? BeginUpdateResourceW(tmp, FALSE) : NULL;
        for (int i = 0; i < g_nab; i++) {
            if (u && !UpdateResourceW(u, (LPCWSTR)RT_STRING, MAKEINTRESOURCEW(g_ab[i].id), g_ab[i].lang, g_ab[i].data, g_ab[i].size)) ok = 0;
            free(g_ab[i].data);
        }
        int n = g_nab;
        g_nab = 0;
        if (!u || !EndUpdateResourceW(u, !ok)) ok = 0;
        if (!ok) { DeleteFileW(tmp); return -1; }
        (void)n;
    }
    /* put the new file in place: directly, or by renaming the one in use */
    if (!MoveFileExW(tmp, dll, MOVEFILE_REPLACE_EXISTING)) {
        if (!MoveFileExW(dll, old, MOVEFILE_REPLACE_EXISTING) || !MoveFileExW(tmp, dll, 0)) {
            MoveFileExW(old, dll, 0);
            DeleteFileW(tmp);
            return -1;
        }
        MoveFileExW(old, NULL, MOVEFILE_DELAY_UNTIL_REBOOT);
    }
    return 1;
}

static DWORD g_game_pid;          /* --from-game <pid>: the waiting game */
#include "report.inc"
#include "repair.inc"
#include "update.inc"                      /* 3.9 */
#include "hotkeys.inc"                     /* 3.9.3 */
static int start_game(void);
static void play(void)
{
    if (!save_state()) return;
    if (g_from_game) {
        g_exit_code = 0;                                                  /* the waiting game goes on */
        if (((rows[R_SCREEN].sel >= 0 && rows[R_SCREEN].sel != rows[R_SCREEN].initial) ||
             rows[R_ENGINEER].sel != rows[R_ENGINEER].initial) && g_game_pid) {
            /* 3.1: the game read its resolution before it opened the launcher, so a new screen size needs a
               fresh start: a second launcher waits for this game to close and starts it again */
            wchar_t self[MAX_PATH], cmd[MAX_PATH + 64];
            GetModuleFileNameW(NULL, self, MAX_PATH);
            _snwprintf(cmd, MAX_PATH + 64, L"\"%s\" --relaunch %lu", self, g_game_pid);
            STARTUPINFOW si;
            PROCESS_INFORMATION pi;
            memset(&si, 0, sizeof si);
            si.cb = sizeof si;
            if (CreateProcessW(self, cmd, NULL, NULL, FALSE, 0, NULL, g_dir, &si, &pi)) {
                CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
                g_exit_code = 3;                                          /* the game closes itself */
            }
        }
        DestroyWindow(g_wnd);
        return;
    }
    if (start_game()) DestroyWindow(g_wnd);
}

static int start_game(void)
{
    SetEnvironmentVariableW(L"EERV_FROM_LAUNCHER", L"1");                 /* so the game does not open us again */
    wchar_t exe[MAX_PATH];
    path(exe, g_aoc ? L"EE-AOC.exe" : L"Empire Earth.exe");             /* 3.9.9 */
    last_set(g_kind);
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    wchar_t cmd[MAX_PATH + 4];
    _snwprintf(cmd, MAX_PATH + 4, L"\"%s\"", exe);
    if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, g_dir, &si, &pi)) {
        wchar_t m[400];
        _snwprintf(m, 400, L"Could not start the game (error %lu):\n%s", GetLastError(), exe);
        MessageBoxW(g_wnd, m, APP, MB_ICONERROR);
        return 0;
    }
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return 1;
}

/* ------------------------------------------------------------------ window */
static void restore_defaults(void)
{
    static const int def[NROWS] = { -1, 0, 5, -1, 0, 0, 1, 0, 2, 2, 1, 1, 1, 1, 1, 1 };    /* see the row order */
    for (int r = 0; r < NROWS; r++) if (def[r] >= 0) rows[r].sel = def[r];
    if (game_is_neoee()) rows[R_ENGINEER].sel = 0;      /* NeoEE: the online players' rules */
    g_preset_base = 2;
    {   /* vertical sync: the game's own check box */
        HKEY k;
        DWORD v = 0, n = sizeof v;
        if (!RegOpenKeyExW(HKEY_CURRENT_USER, gkey(), 0, KEY_READ, &k)) {
            RegQueryValueExW(k, L"Wait for VSync", NULL, NULL, (BYTE *)&v, &n);
            RegCloseKey(k);
        }
        rows[R_VSYNC].sel = v ? 1 : 0;
    }
    for (int k = 0; k < NCHIP; k++) chips[k].on = 1;
    g_keep_fps = -1; g_keep_weather = 0; g_renderer_other = 0;
    g_restore = 1;
    InvalidateRect(g_wnd, NULL, FALSE);
}

static void click(int r, int o)
{
    if (r < 0 || o < 0 || ((rows[r].disabled_mask >> o) & 1)) return;
    rows[r].sel = o;
    if (r == R_PRESET) { apply_preset(o); g_preset_base = o; }
    else if (r >= R_AA) { if (r == R_WEATHER) g_keep_weather = 0; detect_preset(); }
    if (r == R_FPS) g_keep_fps = -1;
    if (r == R_RENDERER) g_renderer_other = 0;
    InvalidateRect(g_wnd, NULL, FALSE);
}

typedef UINT (WINAPI *dpi_for_window_fn)(HWND);
/* 3.9.9: the window is taller now: on a small screen it is made smaller to fit above the taskbar */
static float fit_scale(float s)
{
    RECT wa;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0)) return s;
    float m = (wa.bottom - wa.top - 8) / (float)LH;
    return m > 0.5f && s > m ? m : s;
}
static float window_scale(HWND w)
{
    HMODULE u = GetModuleHandleW(L"user32.dll");
    dpi_for_window_fn f = (dpi_for_window_fn)(void *)GetProcAddress(u, "GetDpiForWindow");
    UINT dpi = f && w ? f(w) : 0;
    if (!dpi) { HDC d = GetDC(NULL); dpi = (UINT)GetDeviceCaps(d, LOGPIXELSX); ReleaseDC(NULL, d); }
    return dpi / 96.0f;
}

static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_NCHITTEST: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(h, &pt);
        int r, o, b;
        hit(pt.x, pt.y, &r, &o, &b);
        if (!b && pt.y < 110 * g_scale) return HTCAPTION;               /* drag the window by its header */
        return HTCLIENT;
    }
    case WM_MOUSEMOVE: {
        int r, o, b;
        hit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), &r, &o, &b);
        if (g_page) {                                   /* 3.9.2 */
            int k = hk_hit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            int nb = b == 3 ? 3 : 0;
            if (k != g_hk_hover || nb != g_hover_btn) { g_hk_hover = k; g_hover_btn = nb; InvalidateRect(h, NULL, FALSE); }
            TRACKMOUSEEVENT t2 = { sizeof t2, TME_LEAVE, h, 0 };
            TrackMouseEvent(&t2);
            SetCursor(LoadCursor(NULL, (k >= 0 || nb) ? IDC_HAND : IDC_ARROW));
            return 0;
        }
        if (r != g_hover_row || o != g_hover_opt || b != g_hover_btn) {
            g_hover_row = r; g_hover_opt = o; g_hover_btn = b;
            InvalidateRect(h, NULL, FALSE);
        }
        TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 };
        TrackMouseEvent(&t);
        SetCursor(LoadCursor(NULL, (o >= 0 || b) ? IDC_HAND : IDC_ARROW));
        return 0;
    }
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) return TRUE;
        break;
    case WM_APP + 7:                          /* 3.9: the update check or the download */
        update_message(h);
        return 0;
    case WM_TIMER:
        if (wp == 77) { update_status(); InvalidateRect(h, NULL, FALSE); return 0; }
        break;
    case WM_MOUSELEAVE:
        g_hover_row = g_hover_opt = -1; g_hover_btn = 0;
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_LBUTTONDOWN: {
        int r, o, b;
        hit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), &r, &o, &b);
        if (g_page) {                                   /* 3.9.3: the hotkeys page */
            if (b == 3) DestroyWindow(h); else hk_click(h, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            return 0;
        }
        if (b == 9) { hk_open(); InvalidateRect(h, NULL, FALSE); return 0; }
        if (b == 1) play();
        else if (b == 2 || b == 3) DestroyWindow(h);
        else if (b == 4) ShellExecuteW(h, L"open", L"notepad.exe", g_ini, g_dir, SW_SHOWNORMAL);
        else if (b == 5) restore_defaults();
        else if (b == 7) make_report(h);
        else if (b == 8 && g_repair) repair_now(h);
        else if (b == 8) update_now(h);           /* 3.9 */
        else if (b >= 20) copies_click(b - 20);                        /* 3.9.9 */
        else if (b >= 10) { chips[b - 10].on ^= 1; detect_preset(); InvalidateRect(h, NULL, FALSE); }
        else click(r, o);
        return 0;
    }
    case WM_KEYDOWN:
        if (g_page) { hk_key(h, wp); return 0; }        /* 3.9.3 */
        if (wp == VK_ESCAPE) DestroyWindow(h);
        else if (wp == VK_RETURN) play();
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        paint(dc);
        EndPaint(h, &ps);
        return 0;
    }
    case 0x02E0: {                            /* WM_DPICHANGED */
        RECT *r = (RECT *)lp;
        g_scale = fit_scale(HIWORD(wp) / 96.0f);
        build_frame();
        SetWindowPos(h, NULL, r->left, r->top, g_cw, g_ch, SWP_NOZORDER | SWP_NOACTIVATE);
        InvalidateRect(h, NULL, FALSE);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(g_exit_code);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

typedef BOOL (WINAPI *set_ctx_fn)(HANDLE);
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show)
{
    (void)prev;
    g_inst = inst;
    g_from_game = cmd && wcsstr(cmd, L"--from-game") != NULL;
    if (g_from_game) g_game_pid = (DWORD)_wtoi(wcsstr(cmd, L"--from-game") + 11);
    const wchar_t *rl = cmd ? wcsstr(cmd, L"--relaunch") : NULL;
    {   /* sharp on high-DPI screens: per-monitor v2 where available, else system DPI */
        HMODULE u = GetModuleHandleW(L"user32.dll");
        set_ctx_fn f = (set_ctx_fn)(void *)GetProcAddress(u, "SetProcessDpiAwarenessContext");
        if (!f || !f((HANDLE)-4)) SetProcessDPIAware();
    }
    GetModuleFileNameW(NULL, g_dir, MAX_PATH);
    wchar_t *s = wcsrchr(g_dir, L'\\');
    if (s) *s = 0;
    path(g_ini, L"ee2k_renderer.ini");
    if (cmd && wcsstr(cmd, L"--repair-admin")) return repair_program_files() ? 0 : 1;   /* 3.7: run as administrator */
    virtualstore_merge();                     /* 3.5 */
    wchar_t exe[MAX_PATH];
    path(exe, L"Empire Earth.exe");
    if (!exists(exe)) { path(exe, L"EE-AOC.exe"); g_aoc = exists(exe); }   /* 3.9.9: The Art of Conquest */
    if (!exists(exe)) {
        MessageBoxW(NULL, L"\"Empire Earth.exe\" was not found next to the launcher. The launcher belongs in the Empire Earth "
                    L"folder (\"Install Re-Vision.bat\" puts it there).", APP, MB_ICONERROR);
        return 1;
    }
    {
        wchar_t p[MAX_PATH];
        path(p, L"neoee.dll");
        int neo = exists(p) || (!g_aoc && game_is_neoee());
        g_kind = g_aoc ? (neo ? K_NEOAOC : K_AOC) : (neo ? K_NEO : K_EE);
    }
    if (g_aoc && cmd && wcsstr(cmd, L"--age-text")) return 0;
    /* 3.9.9: the shortcut opens the copy picked last */
    if (!g_from_game && !rl && !(cmd && (wcsstr(cmd, L"--here") || wcsstr(cmd, L"--age-text")))) {
        int last = last_get();
        if (last >= 0 && last != g_kind) {
            copies_scan();
            if (g_cp[last][0] && g_cp_rv[last] && copies_open(last, 0, 0, 0)) return 0;
        }
    }
    if (!g_aoc) {   /* 3.4: "Age" instead of "Epoch" in the game's text (Setup runs "--age-text" once) */
        int on = GetPrivateProfileIntW(L"Text", L"AgeNotEpoch", 1, g_ini) != 0;
        int r = age_text_file(on);
        age_lobby_files(on);
        neoee_ui_rules();                       /* 3.5 */
        if (cmd && wcsstr(cmd, L"--age-text")) return r < 0 ? 1 : 0;
    }
    if (rl) {                                   /* 3.1: start the game again once the old one has closed */
        HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, (DWORD)_wtoi(rl + 10));
        if (h) { WaitForSingleObject(h, 30000); CloseHandle(h); }
        Sleep(500);
        return start_game() ? 0 : 1;
    }
    OleInitialize(NULL);
    load_fonts();
    copies_scan();                            /* 3.9.9 */
    read_state();
    last_session_check();                     /* 3.6 */
    repair_check();                           /* 3.7 */
    update_check();                           /* 3.9 */
    g_scale = fit_scale(window_scale(NULL));
    build_frame();

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.style = CS_DROPSHADOW;
    wc.lpfnWndProc = wndproc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APP));
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = L"EERVLauncher";
    RegisterClassExW(&wc);
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = wa.left + (wa.right - wa.left - g_cw) / 2, y = wa.top + (wa.bottom - wa.top - g_ch) / 2;
    int at_x = 0, at_y = 0, at = cmd && wcsstr(cmd, L"--at ") && swscanf(wcsstr(cmd, L"--at ") + 5, L"%d %d", &at_x, &at_y) == 2;
    if (at) { x = at_x; y = at_y; }          /* 3.9.9: switched from another copy: in the same place */
    g_wnd = CreateWindowExW(WS_EX_APPWINDOW | (g_from_game ? WS_EX_TOPMOST : 0), wc.lpszClassName, APP,
                            WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
                            x, y, g_cw, g_ch, NULL, NULL, inst, NULL);
    float sc = fit_scale(window_scale(g_wnd));   /* the monitor it opened on may have another scale */
    if (fabsf(sc - g_scale) > 0.01f) {
        g_scale = sc;
        build_frame();
        if (!at) { x = wa.left + (wa.right - wa.left - g_cw) / 2; y = wa.top + (wa.bottom - wa.top - g_ch) / 2; }
        SetWindowPos(g_wnd, NULL, x, y, g_cw, g_ch, SWP_NOZORDER);
    }
    MemoryBarrier();
    if (g_update) PostMessageW(g_wnd, WM_APP + 7, 0, 0);   /* 3.9: the update check finished before the window */
    ShowWindow(g_wnd, g_from_game ? SW_SHOW : show);
    UpdateWindow(g_wnd);
    if (g_from_game) { SetForegroundWindow(g_wnd); SetActiveWindow(g_wnd); }
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    OleUninitialize();
    return (int)msg.wParam;
}
