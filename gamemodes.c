/* Re-Vision 3.9.8: game modes (Fast Start, Nomad, Regicide).
   The game's random map scripts (Data\Random Map Scripts\*.rmv) place each player's starting units: every map
   includes "Common\Common Initial Units" or "Common\Tourney Common Initial Units". With a mode chosen, Re-Vision
   gives the map generator the mode's own file instead (EE2K\modes\<mode>\<that name>.rmv), so any map gets the
   mode's start. The files are read through fopen / CreateFileA of the game and its engine DLL. */
#include "d3d11_backend.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int s_note_pending;                    /* 3.9.9: the mode's rule is still to be shown (once per match) */
int g_mode;                                   /* 0 Standard, 1 Fast Start, 2 Nomad, 3 Regicide (the match's mode) */
static const char *MODE_DIR[4] = { "", "FastStart", "Nomad", "Regicide" };

typedef FILE *(__cdecl *fopen_fn)(const char *, const char *);
typedef HANDLE(WINAPI *cfa_fn)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static fopen_fn real_fopen;
static cfa_fn real_CreateFileA;

/* the mode's copy of a starting-units script, or NULL */
static const char *redirect(const char *path, char *buf, size_t n)
{
    if (!path || g_mode <= 0 || g_mode > 3) return NULL;
    const char *rms = strstr(path, "Random Map Scripts");
    if (!rms) { const char *l = path; (void)l; return NULL; }
    const char *base = strrchr(path, '\\');
    base = base ? base + 1 : path;
    if (_stricmp(base, "Common Initial Units.rmv") && _stricmp(base, "Tourney Common Initial Units.rmv")) return NULL;
    snprintf(buf, n, "%s\\EE2K\\modes\\%s\\%s", g_dir, MODE_DIR[g_mode], base);
    if (GetFileAttributesA(buf) == INVALID_FILE_ATTRIBUTES) return NULL;
    return buf;
}
static int dbg_all;
static void note(const char *what, const char *path, const char *to)
{
    static int n;
    if (path && (strstr(path, ".rmv") || (dbg_all && !strstr(path, ".sst") && !strstr(path, ".SST"))) && n < 3000) { n++; ee_log("modes: %s %s%s%s", what, path, to ? " -> " : "", to ? to : ""); }
}
static FILE *__cdecl my_fopen(const char *p, const char *m);
static void patch_generator(void)               /* the map generator plugin (Default.dll, "UseMapGenerator"): the game
                                                   loads it for each use, so it is watched each time it is loaded */
{
    static HMODULE last;
    HMODULE g = GetModuleHandleA("Default.dll");
    if (!g) return;
    int n = ee_patch_iat(g, "MSVCRT.dll", "fopen", (void *)my_fopen) + ee_patch_iat(g, "msvcrt.dll", "fopen", (void *)my_fopen);
    if (g != last && n) { last = g; ee_log("modes: map generator watched"); }
}
typedef HMODULE(WINAPI *llx_fn)(LPCSTR, HANDLE, DWORD);
static llx_fn real_LoadLibraryExA;
static HMODULE WINAPI my_LoadLibraryExA(LPCSTR name, HANDLE f, DWORD fl)
{
    HMODULE h = real_LoadLibraryExA(name, f, fl);
    if (dbg_all) ee_log("modes: LoadLibraryExA %s", name ? name : "?");
    if (h) patch_generator();
    return h;
}
typedef HMODULE(WINAPI *lla_fn)(LPCSTR);
static lla_fn real_LoadLibraryA;
static HMODULE WINAPI my_LoadLibraryA(LPCSTR name)
{
    HMODULE h = real_LoadLibraryA(name);
    if (dbg_all) ee_log("modes: LoadLibraryA %s", name ? name : "?");
    if (h && name) {
        const char *b = strrchr(name, '\\');
        b = b ? b + 1 : name;
        if (!_stricmp(b, "Default.dll") || !_stricmp(b, "Default")) patch_generator();
    }
    return h;
}
static FILE *__cdecl my_fopen(const char *p, const char *m)
{
    if (p && strstr(p, ".rmv")) patch_generator();
    char b[MAX_PATH];
    const char *r = redirect(p, b, sizeof b);
    note("fopen", p, r);
    return real_fopen(r ? r : p, m);
}
static HANDLE WINAPI my_CreateFileA(LPCSTR p, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD f, HANDLE t)
{
    char b[MAX_PATH];
    const char *r = redirect(p, b, sizeof b);
    note("CreateFileA", p, r);
    return real_CreateFileA(r ? r : p, a, s, sa, c, f, t);
}

void modes_init(void)
{
    char ini[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Modes", "Enabled", 1, ini)) return;
    HMODULE crt = GetModuleHandleA("msvcrt.dll"), k32 = GetModuleHandleA("kernel32.dll");
    real_fopen = (fopen_fn)GetProcAddress(crt, "fopen");
    real_CreateFileA = (cfa_fn)GetProcAddress(k32, "CreateFileA");
    HMODULE exe = GetModuleHandleA(NULL), lle = GetModuleHandleA("Low-Level Engine.dll");
    int n = ee_patch_iat(exe, "msvcrt.dll", "fopen", (void *)my_fopen) + ee_patch_iat(lle, "MSVCRT.dll", "fopen", (void *)my_fopen) +
            ee_patch_iat(exe, "kernel32.dll", "CreateFileA", (void *)my_CreateFileA) + ee_patch_iat(lle, "KERNEL32.dll", "CreateFileA", (void *)my_CreateFileA);
    real_LoadLibraryA = (lla_fn)GetProcAddress(k32, "LoadLibraryA");
    n += ee_patch_iat(exe, "kernel32.dll", "LoadLibraryA", (void *)my_LoadLibraryA) + ee_patch_iat(lle, "KERNEL32.dll", "LoadLibraryA", (void *)my_LoadLibraryA);
    real_LoadLibraryExA = (llx_fn)GetProcAddress(k32, "LoadLibraryExA");
    n += ee_patch_iat(lle, "KERNEL32.dll", "LoadLibraryExA", (void *)my_LoadLibraryExA);
    patch_generator();
    {   extern void modes_ui_init(void); modes_ui_init(); }
    g_mode = GetPrivateProfileIntA("Debug", "ModeTest", 0, ini);         /* tests: a mode without the setup screen */
    dbg_all = GetPrivateProfileIntA("Debug", "ModesTrace", 0, ini);
    ee_log("modes: %d file functions watched, mode %d", n, g_mode);
}

/* ------------------------------------------------------------------ Regicide: a fallen king puts his player out */
/* Each player's king is the hero his starting units bring (the only hero in the first seconds of the match).
   When he is gone from his player's units (dead, or converted), that player resigns: the game's own resign
   (0x5d05cc, the in-game menu's Resign: an EEMResign message, ctor 0x5d125d, sent through the message
   dispatcher at 0x91984c, vtable +0x18, to everyone) - so in an online game every PC sees the same thing.
   This PC resigns for its own player; in single player also for the computer players. */
#include "army.h"
#define EE_PLAYERS 0x918374
#define EE_ME      0x918e84
#define EE_WORLD   0x919774
int net_role(void);
int mi_in_match(void);
static int readable_(const void *p, size_t n)
{
    MEMORY_BASIC_INFORMATION mi;
    if (!p || !VirtualQuery(p, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    return (const BYTE *)p + n <= (const BYTE *)mi.BaseAddress + mi.RegionSize;
}
static struct { BYTE *unit; int state; } s_king[9];       /* state 0 none yet, 1 alive, 2 fallen (resigned) */
static double s_reg_start = -1, s_reg_last = -1;

static BYTE *player_obj(int p)
{
    if (!readable_((void *)(EE_PLAYERS + 4 * p), 4)) return NULL;
    BYTE *pl = *(BYTE **)(EE_PLAYERS + 4 * p);
    return readable_(pl, 0x454) ? pl : NULL;
}
/* the player's living hero; with want set, only that unit */
static BYTE *find_hero(BYTE *pl, BYTE *want)
{
    int guard = 0;
    for (BYTE *e = *(BYTE **)(pl + 0x450); e && guard < 20000; e = *(BYTE **)(e + 0x0c), guard++) {
        if (!readable_(e, 0x40)) break;
        BYTE *u = *(BYTE **)(e + 0x30), *t = *(BYTE **)(e + 0x2c);
        if (!u || *(int *)(e + 0x3c) <= 0 || !*(DWORD *)(e + 0x14) || !readable_(t + 0x4b8, 4)) continue;
        if (want) { if (u == want) return u; continue; }
        int id = *(int *)(t + 0x4b8);
        if (id >= 0 && id <= ARMY_MAXID && army_cat[id] == 10) return u;
    }
    return NULL;
}
static int resign_ok(void)
{
    static int ok = -1;
    if (ok < 0) {
        const BYTE *c = (const BYTE *)0x5d05cc;           /* push 10; call new; ...; call 0x5d125d; mov ecx,[0x91984c] */
        ok = c[0] == 0x6a && c[1] == 0x10 && c[2] == 0xe8 && *(const BYTE *)0x5d05da == 0xe8 &&
             *(const BYTE *)0x5d05e3 == 0x8b && *(const DWORD *)0x5d05e5 == 0x91984c && *(const BYTE *)0x5d125d == 0x8b;
        if (!ok) ee_log("modes: the resign call is not in this game build (Regicide is off)");
    }
    return ok;
}
/* a computer player in single player: what the resign message does for its sender (0x4bb939..0x4bb970), done
   here for that player (the message itself always carries this PC's player) */
static void resign_computer(int p)
{
    static int ok = -1;
    if (ok < 0) {
        const BYTE *c = (const BYTE *)0x4bb95d;          /* push [esi+45c]; mov ecx,edi; push 0; call 0x52e2b7; push 2; mov ecx,esi; call 0x55bcea */
        ok = c[0] == 0xff && c[1] == 0xb6 && *(const DWORD *)(c + 2) == 0x45c && c[0xa] == 0xe8 && c[0xf] == 0x6a && c[0x10] == 2 &&
             c[0x13] == 0xe8 && *(const BYTE *)0x4bb950 == 0x80;
        if (!ok) ee_log("modes: the resign steps are not in this game build");
    }
    BYTE *pl = player_obj(p);
    if (!ok || !pl || !readable_(pl, 0x468) || pl[0x467]) return;
    typedef void (__attribute__((thiscall)) *a_fn)(void *, int, int);
    typedef void (__attribute__((thiscall)) *b_fn)(void *, int);
    ((a_fn)0x52e2b7)((void *)0x918300, 0, *(int *)(pl + 0x45c));
    ((b_fn)0x55bcea)(pl, 2);
    ee_log("modes: Regicide: computer player %d is out (his king fell)", p);
}
static void resign(int p, int me)
{
    if (p != me) { resign_computer(p); return; }
    if (!resign_ok()) return;
    typedef void *(__cdecl *new_fn)(unsigned);
    typedef void (__attribute__((thiscall)) *ctor_fn)(void *);
    typedef void (__attribute__((thiscall)) *send_fn)(void *, void *, int);
    BYTE *m = ((new_fn)0x683718)(0x10);
    if (!m) return;
    ((ctor_fn)0x5d125d)(m);
    void *disp = *(void **)0x91984c;
    if (!readable_(disp, 4)) return;
    ((send_fn)(*(void ***)disp)[6])(disp, m, 0xff);
    ee_log("modes: Regicide: player %d resigns (his king fell)", p);
}

static const wchar_t *MODE_NOTE[4][2] = { { L"", L"" }, { L"FAST START", L"Your town is already built." },
    { L"NOMAD", L"No Town Center: find a good place and build one." }, { L"REGICIDE", L"Protect your king. If he falls, you are out." } };
void modes_frame(void)                                    /* every frame, on the game's thread (Flip) */
{
    int in = mi_in_match();
    { extern void cp_frame(int in_match); cp_frame(in); }    /* 3.10 */
    if (in && s_note_pending && g_mode > 0 && g_mode < 4) {           /* the rule, once, when the match begins */
        s_note_pending = 0;
        toast_show(MODE_NOTE[g_mode][0], MODE_NOTE[g_mode][1], 10000);
    }
    if (g_mode != 3) return;
    if (!in) { s_reg_start = -1; memset(s_king, 0, sizeof s_king); return; }
    BYTE *w = *(BYTE **)EE_WORLD;
    if (!readable_(w, 0xd4)) return;
    double ms = *(float *)(w + 0x94);
    if (s_reg_start < 0 || ms < s_reg_last - 1000.0) { s_reg_start = ms; memset(s_king, 0, sizeof s_king); }
    if (ms - s_reg_last < 500.0 && ms >= s_reg_last) return;
    s_reg_last = ms;
    int me = *(int *)EE_ME, sp = net_role() == 0;
    static int test = -1;                                  /* [Debug] RegicideTest=n: player n's king "falls" at 20 s */
    if (test < 0) { char ini[MAX_PATH]; snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir); test = GetPrivateProfileIntA("Debug", "RegicideTest", 0, ini); }
    for (int p = 1; p < 9; p++) {
        BYTE *pl = player_obj(p);
        if (!pl) continue;
        if (s_king[p].state == 0) {
            if (ms - s_reg_start > 15000.0 || ms > 20000.0) { s_king[p].state = 3; continue; }   /* no king: a loaded game */
            BYTE *k = find_hero(pl, NULL);
            if (k) { s_king[p].unit = k; s_king[p].state = 1; ee_log("modes: Regicide: player %d's king found", p); }
            continue;
        }
        if (s_king[p].state != 1) continue;
        int fell = !find_hero(pl, s_king[p].unit) || (test == p && ms > 20000.0);
        if (!fell) continue;
        s_king[p].state = 2;
        if (p == me) {
            toast_show(L"Your king has fallen", L"Regicide: you are out of this match", 8000);
            resign(p, me);
        } else {
            wchar_t l2[64];
            _snwprintf(l2, 64, L"Player %d is out of this match", p);
            toast_show(L"A king has fallen", l2, 6000);
            if (sp) resign(p, me);
        }
    }
}

/* ------------------------------------------------------------------ the Mode list on the game setup screen */
/* Drawn by Re-Vision under the game's own "Game Unit Limit" (found by its label as the game draws it), after
   the text of that DC session: over the screen, under the cursor. The host (or the single player) picks; the
   choice is kept in ee2k_renderer.ini [Modes] Choice and used when the game is started from this screen
   (Start: EEUIELEStart). 3.9.8: single player only - in a network game every PC makes the map itself, so all
   of them need the same mode; until the host can tell the others, the list says so and Standard is used. */
static const wchar_t *MODE_NAME[4] = { L"Standard", L"Fast Start", L"Nomad", L"Regicide" };
static const wchar_t *MODE_RULE[4][2] = {
    { L"", L"" },
    { L"Your town is already built: three houses", L"and a barracks next to your Capitol." },
    { L"No Capitol, no Town Center: your citizens", L"start spread out. Settle where you like." },
    { L"Every player starts with a king (a hero).", L"If your king falls, you are out." } };
static int s_choice = -1, s_open_list, s_ctx;          /* s_ctx: 0 closed, 1 single player, 2 host, 3 client */
static int s_random;                                      /* "Random Map" is the game type on the screen */
static DWORD s_lbl_frame;
static double s_lbl_t;                                   /* when the label was last drawn */
static RECT s_lbl, s_lbl_prev;                            /* "Game Unit Limit" and "Ending Age" labels (game pixels) */
static RECT s_field, s_list, s_rule;                      /* this frame's places (game pixels) */
static ID3D11Texture2D *s_ftex, *s_rtex, *s_ltex2;
static ID3D11ShaderResourceView *s_fsrv, *s_rsrv, *s_lsrv2;
static int s_ftw, s_fth, s_rtw, s_rth, s_ltw2, s_lth2;
static unsigned s_fh, s_rh, s_lh2;

static void ini_path(char *ini, size_t n) { snprintf(ini, n, "%s\\ee2k_renderer.ini", g_dir); }
static int choice(void)
{
    if (s_choice < 0) {
        char ini[MAX_PATH];
        ini_path(ini, sizeof ini);
        s_choice = GetPrivateProfileIntA("Modes", "Choice", 0, ini);
        if (s_choice < 0 || s_choice > 3) s_choice = 0;
    }
    return s_choice;
}
static void set_choice(int c)
{
    char ini[MAX_PATH], v[8];
    ini_path(ini, sizeof ini);
    s_choice = c;
    snprintf(v, sizeof v, "%d", c);
    WritePrivateProfileStringA("Modes", "Choice", v, ini);
}
static int usable(void) { return s_ctx == 1; }            /* single player (see above) */

int modes_note_text(const char *s, int x, int y, int w, int h)
{
    if (!s_ctx) return 0;
    if (!strcmp(s, "Random Map")) { s_random = 1; return 0; }
    if (!strcmp(s, "Ending Age")) { SetRect(&s_lbl_prev, x, y, x + w, y + h); return 0; }
    if (strcmp(s, "Game Unit Limit")) return 0;
    SetRect(&s_lbl, x, y, x + w, y + h);
    s_lbl_frame = G.frames;
    s_lbl_t = ee_now();
    return 1;
}

int gamma_inverse(int ch, int v);
#define KEYC 0x00ff00ffu
static HFONT font(float px, int bold) { return CreateFontW(-(int)(px + 0.5f), 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI"); }
static void upload(const DWORD *px, int w, int h, ID3D11Texture2D **tex, ID3D11ShaderResourceView **srv, int *tw, int *th)
{
    if (!*tex || *tw != w || *th != h) {
        SAFE_RELEASE(*srv); SAFE_RELEASE(*tex);
        D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (SUCCEEDED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, tex))) ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)*tex, NULL, srv);
        *tw = w; *th = h;
    }
    if (*tex) ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)*tex, 0, NULL, px, (UINT)w * 4, 0);
}
/* a picture drawn with GDI at 2x on the key colour, made 1x with alpha (opaque parts: panels; text on them) */
typedef void (*paint_fn)(HDC dc, float s, int w, int h);
static void make(int w, int h, paint_fn paint, int alpha, ID3D11Texture2D **tex, ID3D11ShaderResourceView **srv, int *tw, int *th)
{
    int W2 = w * 2, H2 = h * 2;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W2; bi.bmiHeader.biHeight = -H2; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    DWORD *px = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&px, NULL, 0);
    if (!bm) { DeleteDC(dc); return; }
    HGDIOBJ ob = SelectObject(dc, bm);
    for (int i = 0; i < W2 * H2; i++) px[i] = KEYC;
    SetBkMode(dc, TRANSPARENT);
    paint(dc, 2.0f, W2, H2);
    GdiFlush();
    DWORD *out = malloc((size_t)w * h * 4);
    if (out) {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int r = 0, g = 0, b = 0, k = 0;
                for (int j = 0; j < 2; j++)
                    for (int i = 0; i < 2; i++) {
                        DWORD v = px[(y * 2 + j) * W2 + x * 2 + i] & 0xffffff;
                        if (v == KEYC) continue;
                        r += v >> 16 & 255; g += v >> 8 & 255; b += v & 255; k++;
                    }
                out[y * w + x] = k ? (DWORD)(k * alpha / 4) << 24 | (DWORD)gamma_inverse(0, r / k) << 16 | (DWORD)gamma_inverse(1, g / k) << 8 |
                                     (DWORD)gamma_inverse(2, b / k) : 0;
            }
        upload(out, w, h, tex, srv, tw, th);
        free(out);
    }
    SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc);
}
static void box(HDC dc, int x0, int y0, int x1, int y1, COLORREF fill, COLORREF edge, int lw)
{
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = lw ? CreatePen(PS_INSIDEFRAME, lw, edge) : (HPEN)GetStockObject(NULL_PEN);
    HGDIOBJ o1 = SelectObject(dc, br), o2 = SelectObject(dc, pen);
    Rectangle(dc, x0, y0, x1 + 1, y1 + 1);
    SelectObject(dc, o1); SelectObject(dc, o2);
    DeleteObject(br);
    if (lw) DeleteObject(pen);
}
static void text(HDC dc, HFONT f, COLORREF c, int x0, int y0, int x1, int y1, UINT fmt, const wchar_t *t)
{
    RECT r = { x0, y0, x1, y1 };
    HGDIOBJ o = SelectObject(dc, f);
    SetTextColor(dc, c);
    DrawTextW(dc, t, -1, &r, fmt | DT_NOPREFIX | DT_SINGLELINE);
    SelectObject(dc, o);
}
#define RGBC(x) RGB((x) >> 16 & 255, (x) >> 8 & 255, (x) & 255)
static const COLORREF C_BG = RGBC(0x0a1424), C_EDGE = RGBC(0x4aa8b4), C_TXT = RGBC(0xecf0f6), C_GOLD = RGBC(0xf0c16a),
                      C_CYAN = RGBC(0x5dc8d2), C_DIM = RGBC(0x96a5b9), C_HI = RGBC(0x1c4a6e);
static int s_hover = -1;
static float s_k;                                         /* the screen's scale (pixels at 1440 rows) */

/* the label, the field and (open) the list, in one picture: label row, then the field, then the list */
static int s_lab_h, s_fld_h, s_row_h, s_fld_w;
static void paint_field(HDC dc, float s, int W2, int H2)
{
    (void)H2;
    float k = s_k * s;
    HFONT fl = font(24 * k, 0), ft = font(15 * k, 1), fv = font(19 * k, 0);
    /* label: "Mode" and a small gold RE-VISION (on a panel the colour of the screen's own background) */
    text(dc, fl, C_TXT, 0, 0, W2, (int)(s_lab_h * s), DT_LEFT | DT_VCENTER, L"Mode");
    SIZE m; HGDIOBJ o = SelectObject(dc, fl); GetTextExtentPoint32W(dc, L"Mode", 4, &m); SelectObject(dc, o);
    text(dc, ft, C_GOLD, m.cx + (int)(8 * k), 0, W2, (int)(s_lab_h * s * 0.8f), DT_LEFT | DT_VCENTER, L"RE-VISION");
    int fy = (int)(s_lab_h * s), fh = (int)(s_fld_h * s), fw = (int)(s_fld_w * s), aw = (int)(22 * k);
    int off = !usable();
    box(dc, 0, fy, fw, fy + fh, C_BG, C_EDGE, (int)(1 * k + 0.5f) > 0 ? (int)(1 * k + 0.5f) : 1);
    const wchar_t *cur = off ? (s_ctx == 1 ? MODE_NAME[0] : L"Standard (single player only for now)") : MODE_NAME[choice()];
    text(dc, fv, off ? C_DIM : C_TXT, (int)(5 * k), fy, fw - (int)(4 * k), fy + fh, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, cur);
    box(dc, fw + (int)(4 * k), fy, fw + (int)(4 * k) + aw, fy + fh, RGBC(0x14243a), C_EDGE, 1);
    {
        HBRUSH br = CreateSolidBrush(off ? C_DIM : RGBC(0x96dce6));
        HGDIOBJ ob = SelectObject(dc, br), op = SelectObject(dc, GetStockObject(NULL_PEN));
        int ax = fw + (int)(4 * k) + aw / 2, ay = fy + fh / 2;
        POINT p[3] = { { ax - (int)(6 * k), ay - (int)(4 * k) }, { ax + (int)(6 * k), ay - (int)(4 * k) }, { ax, ay + (int)(5 * k) } };
        Polygon(dc, p, 3);
        SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(br);
    }
    if (s_open_list) {
        int ly = fy + fh, rh = (int)(s_row_h * s);
        box(dc, 0, ly, fw, ly + 4 * rh + (int)(8 * k), C_BG, C_EDGE, (int)(2 * k));
        for (int i = 0; i < 4; i++) {
            int y = ly + (int)(4 * k) + i * rh;
            if (i == s_hover || (s_hover < 0 && i == choice())) box(dc, (int)(3 * k), y, fw - (int)(3 * k), y + rh - 1, C_HI, 0, 0);
            text(dc, fv, C_TXT, (int)(8 * k), y, fw, y + rh, DT_LEFT | DT_VCENTER, MODE_NAME[i]);
            if (i == 0) box(dc, (int)(8 * k), y + rh, fw - (int)(8 * k), y + rh + (int)(1 * k), RGBC(0x2a5a64), 0, 0);
        }
    }
    DeleteObject(fl); DeleteObject(ft); DeleteObject(fv);
}
static void paint_rule(HDC dc, float s, int W2, int H2)
{
    float k = s_k * s;
    int c = choice();
    HFONT fh = font(16 * k, 1), fn = font(30 * k, 1), fb = font(16 * k, 0), fs = font(15 * k, 0);
    box(dc, 0, 0, W2 - 1, H2 - 1, RGBC(0x08101e), C_GOLD, (int)(2 * k));
    int x = (int)(18 * k);
    text(dc, fh, C_CYAN, x, (int)(12 * k), W2, (int)(34 * k), DT_LEFT | DT_VCENTER, L"RE-VISION MODE");
    text(dc, fn, C_GOLD, x, (int)(34 * k), W2, (int)(76 * k), DT_LEFT | DT_VCENTER, MODE_NAME[c]);
    text(dc, fb, C_TXT, x, (int)(84 * k), W2, (int)(106 * k), DT_LEFT | DT_VCENTER, MODE_RULE[c][0]);
    text(dc, fb, C_TXT, x, (int)(106 * k), W2, (int)(128 * k), DT_LEFT | DT_VCENTER, MODE_RULE[c][1]);
    text(dc, fs, C_DIM, x, (int)(144 * k), W2, (int)(166 * k), DT_LEFT | DT_VCENTER, L"Works with any map and the other options");
    text(dc, fs, C_DIM, x, (int)(166 * k), W2, (int)(188 * k), DT_LEFT | DT_VCENTER, L"on this screen. Computer players don't");
    text(dc, fs, C_DIM, x, (int)(188 * k), W2, (int)(210 * k), DT_LEFT | DT_VCENTER, L"know the special rules.");
    DeleteObject(fh); DeleteObject(fn); DeleteObject(fb); DeleteObject(fs);
}

void modes_draw(void)                                     /* text.c: the session that drew "Game Unit Limit" */
{
    static DWORD drawn, calls;
    if (!s_ctx || drawn == G.frames + 1) return;
    if (dbg_all && (++calls % 50) == 1) ee_log("modes: setup drawn %lu times (frame %lu)", calls, (unsigned long)G.frames);
    drawn = G.frames + 1;
    int W = G.rt_w, H = G.rt_h;
    s_k = H / 1440.0f;
    int rowdy = s_lbl_prev.bottom > s_lbl_prev.top && s_lbl.top > s_lbl_prev.top ? s_lbl.top - s_lbl_prev.top : (int)(113 * s_k);
    s_lab_h = s_lbl.bottom - s_lbl.top; if (s_lab_h < 10) s_lab_h = (int)(28 * s_k);
    s_fld_h = (int)(24 * s_k + 0.5f); s_row_h = (int)(30 * s_k + 0.5f);
    s_fld_w = (int)(371.0f * W / 2560.0f);
    int x0 = s_lbl.left, y0 = s_lbl.top + rowdy;
    int w = s_fld_w + (int)(30 * s_k), h = s_lab_h + s_fld_h + (s_open_list ? 4 * s_row_h + (int)(10 * s_k) : 2);
    SetRect(&s_field, x0, y0 + s_lab_h, x0 + w, y0 + s_lab_h + s_fld_h);
    SetRect(&s_list, x0, y0 + s_lab_h + s_fld_h, x0 + s_fld_w, y0 + s_lab_h + s_fld_h + (s_open_list ? 4 * s_row_h + (int)(8 * s_k) : 0));
    extern int g_cursor_x, g_cursor_y;
    s_hover = -1;
    int hx = g_cursor_x, hy = g_cursor_y;
    {   /* Windows' own pointer when the game's is not over the list (see modes_click) */
        extern RECT g_game_dst;
        extern HWND g_panel_hwnd;
        POINT q, c0 = { hx, hy };
        if (s_open_list && !PtInRect(&s_list, c0) && g_panel_hwnd && GetCursorPos(&q) && ScreenToClient(g_panel_hwnd, &q) &&
            g_game_dst.right > g_game_dst.left && g_game_dst.bottom > g_game_dst.top) {
            hx = (int)((q.x - g_game_dst.left) * (float)G.rt_w / (g_game_dst.right - g_game_dst.left));
            hy = (int)((q.y - g_game_dst.top) * (float)G.rt_h / (g_game_dst.bottom - g_game_dst.top));
        }
    }
    if (s_open_list && hx >= s_list.left && hx < s_list.right && hy >= s_list.top + (int)(4 * s_k))
        s_hover = (hy - s_list.top - (int)(4 * s_k)) / s_row_h;
    if (s_hover > 3) s_hover = -1;
    unsigned hs = (unsigned)(choice() * 7 + s_open_list * 31 + (s_hover + 2) * 131 + usable() * 977 + s_ctx * 5) ^ (unsigned)(w * 3 + h * 1009) ^ (unsigned)gamma_inverse(1, 200) << 20;
    if (!s_ftex || hs != s_fh) { make(w, h, paint_field, 250, &s_ftex, &s_fsrv, &s_ftw, &s_fth); s_fh = hs; }
    ID3D11RenderTargetView *rtv = active_rtv();
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &rtv, NULL);
    if (s_fsrv) { RECT d = { x0, y0, x0 + s_ftw, y0 + s_fth }; quad_draw(s_fsrv, &d, NULL, s_ftw, s_fth, 4, W, H, NULL); }
    SetRectEmpty(&s_rule);
    if (usable() && choice() > 0) {                       /* the rule, in the right-hand column */
        int rw = (int)(410.0f * W / 2560.0f), rh = (int)(220 * s_k);
        int rx = (int)(1790.0f * W / 2560.0f), ry = y0 + (int)(36 * s_k);   /* under the Cheat Codes box */
        unsigned rhs = (unsigned)choice() * 13u ^ (unsigned)(rw * 7 + rh) ^ (unsigned)gamma_inverse(1, 200) << 20;
        if (!s_rtex || rhs != s_rh) { make(rw, rh, paint_rule, 240, &s_rtex, &s_rsrv, &s_rtw, &s_rth); s_rh = rhs; }
        if (s_rsrv) { SetRect(&s_rule, rx, ry, rx + s_rtw, ry + s_rth); quad_draw(s_rsrv, &s_rule, NULL, s_rtw, s_rth, 4, W, H, NULL); }
    }
    device_invalidate_rt();
    (void)s_ltex2; (void)s_lsrv2; (void)s_ltw2; (void)s_lth2; (void)s_lh2;
}

int modes_click(int gx, int gy)                           /* panel.c: a left click (game pixels); 1 = it was ours */
{
    if (!s_ctx || s_lbl.right <= s_lbl.left) { s_open_list = 0; return 0; }
    if (ee_now() - s_lbl_t > 4000.0) return 0;           /* the setup screen is not drawn any more */
    POINT p = { gx, gy };
    /* 3.9.9: also where Windows' own pointer is (NeoEE's dreXmod can draw the pointer itself, and the game's
       cursor position is then not seen): mapped from the window to the game's pixels */
    {
        extern RECT g_game_dst;
        extern HWND g_panel_hwnd;
        POINT q;
        if (!PtInRect(&s_field, p) && !(s_open_list && PtInRect(&s_list, p)) && g_panel_hwnd && GetCursorPos(&q) && ScreenToClient(g_panel_hwnd, &q) &&
            g_game_dst.right > g_game_dst.left && g_game_dst.bottom > g_game_dst.top) {
            POINT g2 = { (LONG)((q.x - g_game_dst.left) * (float)G.rt_w / (g_game_dst.right - g_game_dst.left)),
                         (LONG)((q.y - g_game_dst.top) * (float)G.rt_h / (g_game_dst.bottom - g_game_dst.top)) };
            if (PtInRect(&s_field, g2) || (s_open_list && PtInRect(&s_list, g2))) p = g2;
        }
    }
    {   /* the first clicks on this screen go to the log (they tell why a click was not taken) */
        static int n;
        if (dbg_all || n < 6) { n++; ee_log("modes: click %ld,%ld (game cursor %d,%d), field %ld,%ld-%ld,%ld, list %s", p.x, p.y, gx, gy, s_field.left, s_field.top,
                                         s_field.right, s_field.bottom, s_open_list ? "open" : "closed"); }
    }
    static double last;                                   /* one click can arrive by two input paths */
    double now = ee_now();
    if (now - last < 250.0 && (PtInRect(&s_field, p) || (s_open_list && PtInRect(&s_list, p)) || s_open_list)) return 1;
    if (s_open_list || PtInRect(&s_field, p)) last = now;
    if (s_open_list) {
        if (PtInRect(&s_list, p)) {
            int i = (gy - s_list.top - (int)(4 * s_k)) / s_row_h;
            if (i >= 0 && i < 4) { set_choice(i); ee_log("modes: %ls chosen", MODE_NAME[i]); }
        }
        s_open_list = 0;
        return 1;
    }
    if (PtInRect(&s_field, p)) { if (usable()) s_open_list = 1; ee_log("modes: the list %s", usable() ? "opens" : "is for single player"); return 1; }
    return 0;
}

/* the game setup screen's events: opened as single player / host / client, closed by Start or Cancel */
typedef int(__attribute__((thiscall)) *ev_fn)(void *, void *, void *);
static ev_fn o_sp, o_srv, o_cli, o_start, o_cancel;
static void opened(int ctx) { s_ctx = ctx; s_open_list = 0; s_random = 0; g_mode = 0; }
static int __attribute__((thiscall)) my_sp(void *s, void *a, void *b) { opened(1); return o_sp(s, a, b); }
static int __attribute__((thiscall)) my_srv(void *s, void *a, void *b) { opened(2); return o_srv(s, a, b); }
static int __attribute__((thiscall)) my_cli(void *s, void *a, void *b) { opened(3); return o_cli(s, a, b); }
static int __attribute__((thiscall)) my_start(void *s, void *a, void *b)
{
    g_mode = usable() && s_random ? choice() : 0;
    s_note_pending = g_mode > 0;
    { extern void cp_match_starts(int sp, int mode); cp_match_starts(usable() && s_random, g_mode); }   /* 3.10: the computer players */
    ee_log("modes: the game starts (%s, %ls)", s_ctx == 1 ? "single player" : s_ctx == 2 ? "host" : "client", MODE_NAME[g_mode]);
    s_ctx = 0; s_open_list = 0;
    return o_start(s, a, b);
}
static int __attribute__((thiscall)) my_cancel(void *s, void *a, void *b) { s_ctx = 0; s_open_list = 0; return o_cancel(s, a, b); }
static int hook_ev(DWORD at, DWORD expect, void *repl, ev_fn *orig)
{
    DWORD old;
    if (*(DWORD *)at != expect || !VirtualProtect((void *)at, 4, PAGE_READWRITE, &old)) return 0;
    *orig = *(ev_fn *)at;
    *(void **)at = repl;
    VirtualProtect((void *)at, 4, old, &old);
    return 1;
}
void modes_ui_init(void)
{
    int n = hook_ev(0x8311bc, 0x5cecd9, (void *)my_sp, &o_sp) + hook_ev(0x824c48, 0x5ce4bd, (void *)my_srv, &o_srv) +
            hook_ev(0x824c5c, 0x5ceb65, (void *)my_cli, &o_cli) + hook_ev(0x830e00, 0x5c9b91, (void *)my_start, &o_start) +
            hook_ev(0x830e14, 0x5c9a0b, (void *)my_cancel, &o_cancel);
    ee_log("modes: setup screen watched (%d of 5)", n);
}
void modes_release(void)
{
    SAFE_RELEASE(s_fsrv); SAFE_RELEASE(s_ftex); s_ftw = s_fth = 0; s_fh = 0;
    SAFE_RELEASE(s_rsrv); SAFE_RELEASE(s_rtex); s_rtw = s_rth = 0; s_rh = 0;
}
