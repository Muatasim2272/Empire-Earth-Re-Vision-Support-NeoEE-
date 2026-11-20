/* techtree.c - Re-Vision 3.9: the tech tree in the game
 *
 * F11 (in a match) shows what each age brings and where: for every building the new units, research,
 * buildings and wonders of that age, with their price. It opens on the player's own age; Left / Right
 * (or the arrows at the top) go through the ages, Esc or F11 closes it. While it is open the game gets
 * no input (as with the settings panel).
 *
 * The list is made from the mod's rules (techtree.h, tools/gen_techtree.py). The names come from the
 * game's own Language.dll, so a game in another language shows its own names.
 * [Renderer] TechTree=0 turns it off; TechTreeKey=F9 / F10 / F11 picks the key.
 */
#include "d3d11_backend.h"
#include <stdlib.h>
#include <wchar.h>
#include "techtree.h"

extern char g_dir[MAX_PATH];
int mi_in_match(void);

#define LW 2560.0f
#define LH 1440.0f
static volatile LONG s_open;
static int s_age;                         /* 0..13 */
static float s_k = 1, s_ox, s_oy;
static ID3D11Texture2D *s_tex;
static ID3D11ShaderResourceView *s_srv;
static int s_tw, s_th;
static unsigned s_hash;
static RECT s_prev, s_next, s_close;      /* in the layout's pixels */

static const wchar_t *AGE[14] = { L"Prehistoric Age", L"Stone Age", L"Copper Age", L"Bronze Age", L"Dark Age", L"Middle Age",
                                  L"Renaissance", L"Imperial Age", L"Industrial Age", L"Atomic Age - WW I", L"Atomic Age - WW II",
                                  L"Atomic Age - Modern", L"Digital Age", L"Nano Age" };
static const unsigned short AGE_LANG[14] = { 9065, 0, 9167, 0, 0, 0, 0, 9153, 0, 0, 0, 0, 0, 0 };

static int tt_on(void)
{
    static int v = -1;
    if (v < 0) {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        v = GetPrivateProfileIntA("Renderer", "TechTree", 1, ini) != 0;
    }
    return v;
}
/* the key that opens it, as a DirectInput key code and a Windows key code */
int techtree_key_code(int *vk)
{
    static int dik = -1, v;
    if (dik < 0) {
        char ini[MAX_PATH], k[16];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        GetPrivateProfileStringA("Renderer", "TechTreeKey", "F11", k, sizeof k, ini);
        dik = 0x57; v = VK_F11;
        if (!_stricmp(k, "F9")) { dik = 0x43; v = VK_F9; }
        else if (!_stricmp(k, "F10")) { dik = 0x44; v = VK_F10; }
        else if (!_stricmp(k, "F8")) { dik = 0x42; v = VK_F8; }
        if (!tt_on()) dik = 0;
    }
    if (vk) *vk = v;
    return dik;
}

static HMODULE lang_dll(void)
{
    static HMODULE h;
    static int tried;
    if (!h && !tried) {
        tried = 1;
        h = GetModuleHandleA("Language.dll");
        if (!h) {
            char p[MAX_PATH];
            snprintf(p, sizeof p, "%s\\Language.dll", g_dir);
            h = LoadLibraryExA(p, NULL, LOAD_LIBRARY_AS_DATAFILE);
        }
    }
    return h;
}
static void name_of(unsigned id, const char *en, wchar_t *out, int n)
{
    out[0] = 0;
    HMODULE h = lang_dll();
    if (h && id) LoadStringW(h, id, out, n);
    if (!out[0]) MultiByteToWideChar(CP_ACP, 0, en, -1, out, n);
}

/* 3.9.6: the name of age e (1..14) for the top bar's next-age tooltip (matchinfo.c) */
void techtree_age_name(int e, wchar_t *out, int n)
{
    out[0] = 0;
    if (e < 1 || e > 14) return;
    name_of(AGE_LANG[e - 1], "", out, n);
    if (!out[0]) _snwprintf(out, n, L"%s", AGE[e - 1]);
}

int techtree_capture(void) { return s_open; }
void techtree_toggle(void)
{
    if (s_open) { s_open = 0; return; }
    if (!tt_on() || !mi_in_match()) return;
    s_age = g_epoch >= 1 && g_epoch <= 14 ? g_epoch - 1 : 0;
    s_hash = 0;
    s_open = 1;
}
void techtree_key(int dik)
{
    if (dik == 0x01 || dik == techtree_key_code(NULL)) s_open = 0;              /* Esc, the key */
    else if (dik == 0xcb && s_age > 0) s_age--;                                  /* Left */
    else if (dik == 0xcd && s_age < 13) s_age++;                                 /* Right */
}
static int inr(const RECT *r, float x, float y) { return x >= r->left && x < r->right && y >= r->top && y < r->bottom; }
void techtree_click(float wx, float wy)
{
    float x = (wx - s_ox) / s_k, y = (wy - s_oy) / s_k;
    if (inr(&s_prev, x, y) && s_age > 0) s_age--;
    else if (inr(&s_next, x, y) && s_age < 13) s_age++;
    else if (inr(&s_close, x, y)) s_open = 0;
}

/* ------------------------------------------------------------------ drawing (GDI, into a texture) */
static float S;                                   /* layout pixels -> texture pixels */
static HFONT font(float px, int bold)
{
    return CreateFontW(-(int)(px * S), 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
}
static void fillr(HDC dc, float x, float y, float w, float h, COLORREF c)
{
    RECT r = { (LONG)(x * S), (LONG)(y * S), (LONG)((x + w) * S), (LONG)((y + h) * S) };
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}
static void frame(HDC dc, float x, float y, float w, float h, COLORREF c, float t)
{
    fillr(dc, x, y, w, t, c); fillr(dc, x, y + h - t, w, t, c); fillr(dc, x, y, t, h, c); fillr(dc, x + w - t, y, t, h, c);
}
static int text(HDC dc, HFONT f, COLORREF c, float x, float y, float w, float h, UINT fl, const wchar_t *s)
{
    SelectObject(dc, f);
    SetTextColor(dc, c);
    RECT r = { (LONG)(x * S), (LONG)(y * S), (LONG)((x + w) * S), (LONG)((y + h) * S) };
    return DrawTextW(dc, s, -1, &r, fl | DT_NOPREFIX);
}
static float text_w(HDC dc, HFONT f, const wchar_t *s)
{
    SIZE z = { 0, 0 };
    SelectObject(dc, f);
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &z);
    return z.cx / S;
}
#define C(rgb) RGB((rgb) >> 16 & 255, (rgb) >> 8 & 255, (rgb) & 255)

static const COLORREF RESCOL[5] = { C(0xe8a25a), C(0xb58a5a), C(0xa9b3bf), C(0xf0c95a), C(0x8fa3b8) };
static const wchar_t *RESL[5] = { L"F", L"W", L"S", L"G", L"I" };
static const wchar_t *KIND[5] = { L"RESEARCH", L"UNIT", L"", L"BUILDING", L"WONDER" };
static const COLORREF KINDC[5] = { C(0x5dc8d2), C(0x86f5b0), 0, C(0xd8c49a), C(0xf0c16a) };

typedef struct { int place, n, idx[64]; float h; } Card;

static void render(int W, int H)
{
    S = s_k;
    int w = W, h = H;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bm) { DeleteDC(dc); return; }
    HGDIOBJ obm = SelectObject(dc, bm);
    DWORD *px = bits;
    for (int y = 0; y < h; y++) {
        float g = (float)y / h;
        DWORD c = (DWORD)(7 + 8 * g) << 16 | (DWORD)(13 + 12 * g) << 8 | (DWORD)(24 + 18 * g);
        for (int x = 0; x < w; x++) px[(size_t)y * w + x] = c;
    }
    SetBkMode(dc, TRANSPARENT);
    float ox = s_ox / S, oy = s_oy / S;           /* the layout's corner in layout pixels (the picture is the whole window) */
    HFONT f_title = font(56, 1), f_age = font(34, 1), f_nav = font(24, 1), f_hint = font(19, 0), f_card = font(24, 1),
          f_item = font(20, 1), f_eff = font(17, 0), f_tag = font(13, 1), f_cost = font(18, 1), f_empty = font(22, 0);
    HGDIOBJ of = SelectObject(dc, f_title);
    text(dc, f_title, C(0xf0c16a), ox + 80, oy + 40, 900, 70, DT_LEFT | DT_SINGLELINE, L"TECH TREE");
    wchar_t an[64], line[160];
    name_of(AGE_LANG[s_age], "", an, 64);
    if (!an[0]) wcscpy(an, AGE[s_age]);
    int mine = g_epoch - 1 == s_age;
    _snwprintf(line, 160, L"%s%s", an, mine ? L"  \x00b7  your age" : L"");
    text(dc, f_age, C(0xe2e8f2), ox + 82, oy + 112, 1400, 46, DT_LEFT | DT_SINGLELINE, line);
    text(dc, f_hint, C(0x7d8ea6), ox + 84, oy + 160, 1600, 30, DT_LEFT | DT_SINGLELINE,
         L"What this age brings, and where.     Left / Right arrow keys: other ages      Esc: close");
    /* the arrows and close, top right */
    SetRect(&s_prev, (int)(LW - 80 - 3 * 230 - 40), 52, (int)(LW - 80 - 2 * 230 - 40), 104);
    SetRect(&s_next, (int)(LW - 80 - 2 * 230 - 20), 52, (int)(LW - 80 - 230 - 20), 104);
    SetRect(&s_close, (int)(LW - 80 - 230), 52, (int)(LW - 80), 104);
    const RECT *bt[3] = { &s_prev, &s_next, &s_close };
    wchar_t bl[3][48];
    _snwprintf(bl[0], 48, s_age > 0 ? L"<   %s" : L"", s_age > 0 ? AGE[s_age - 1] : L"");
    _snwprintf(bl[1], 48, s_age < 13 ? L"%s   >" : L"", s_age < 13 ? AGE[s_age + 1] : L"");
    wcscpy(bl[2], L"CLOSE");
    for (int i = 0; i < 3; i++) {
        int on = i == 2 || (i == 0 ? s_age > 0 : s_age < 13);
        float x = ox + bt[i]->left, y = oy + bt[i]->top, bw = (float)(bt[i]->right - bt[i]->left), bh = (float)(bt[i]->bottom - bt[i]->top);
        fillr(dc, x, y, bw, bh, i == 2 ? C(0x1c4a6e) : C(0x0c1729));
        frame(dc, x, y, bw, bh, on ? C(0x5dc8d2) : C(0x22384f), 2);
        text(dc, f_nav, on ? C(0xffffff) : C(0x46566c), x, y, bw, bh, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, bl[i]);
    }
    {   /* the ages, as a row of marks under the header */
        float x0 = ox + 80, ww = LW - 160, y = oy + 208;
        for (int a = 0; a < 14; a++) {
            float x = x0 + a * ww / 14;
            fillr(dc, x + 2, y, ww / 14 - 4, a == s_age ? 6 : 3, a == s_age ? C(0xf0c16a) : a == g_epoch - 1 ? C(0x5dc8d2) : C(0x22384f));
        }
    }
    /* the cards: one per building, in four columns (each card goes to the shortest column) */
    static Card cards[TT_NPLACE];
    int nc = 0;
    for (int p = 0; p < TT_NPLACE; p++) {
        Card *c = &cards[nc];
        c->place = p; c->n = 0;
        for (int i = 0; i < TT_NITEM && c->n < 64; i++)
            if (tt_item[i].age == s_age && tt_item[i].place == p) c->idx[c->n++] = i;
        if (!c->n) continue;
        float hh = 64;
        for (int j = 0; j < c->n; j++) hh += 50;
        c->h = hh + 12;
        nc++;
    }
    const int NCOL = 4;
    float colw = (LW - 160 - (NCOL - 1) * 28) / NCOL, coly[4];
    for (int i = 0; i < NCOL; i++) coly[i] = 240;
    if (!nc) text(dc, f_empty, C(0x7d8ea6), ox + 80, oy + 260, 1600, 40, DT_LEFT | DT_SINGLELINE, L"Nothing new in this age.");
    for (int ci = 0; ci < nc; ci++) {
        Card *c = &cards[ci];
        int col = 0;
        for (int i = 1; i < NCOL; i++) if (coly[i] < coly[col]) col = i;
        float x = ox + 80 + col * (colw + 28), y = oy + coly[col];
        if (coly[col] + c->h > LH - 40) {                     /* no room: shorten it */
            float room = LH - 40 - coly[col];
            if (room < 120) continue;
            c->n = (int)((room - 76) / 50);
            c->h = room;
        }
        coly[col] += c->h + 24;
        fillr(dc, x, y, colw, c->h, C(0x0c1628));
        frame(dc, x, y, colw, c->h, C(0x22384f), 1);
        fillr(dc, x, y, 4, c->h, C(0x5dc8d2));
        wchar_t pn[96];
        name_of(tt_place[c->place].lang, tt_place[c->place].en, pn, 96);
        if (tt_place[c->place].obj == 32) wcscpy(pn, L"Built by citizens");
        text(dc, f_card, C(0xffffff), x + 22, y + 14, colw - 40, 34, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, pn);
        fillr(dc, x + 22, y + 54, colw - 44, 1, C(0x22384f));
        for (int j = 0; j < c->n; j++) {
            const TTItem *it = &tt_item[c->idx[j]];
            float iy = y + 64 + j * 50;
            wchar_t nm[200], *eff = NULL;
            name_of(it->lang, it->en, nm, 200);
            wchar_t *colon = it->kind == 0 || it->kind == 4 ? wcschr(nm, L':') : NULL;   /* "Irrigation: +15% Farm Gather Rate" */
            if (colon) { *colon = 0; eff = colon + 1; while (*eff == L' ') eff++; }
            /* the price, right */
            float cx = x + colw - 18;
            for (int r = 4; r >= 0; r--) {
                if (!it->cost[r]) continue;
                wchar_t v[16];
                _snwprintf(v, 16, L"%d", it->cost[r]);
                float tw = text_w(dc, f_cost, v), lw = text_w(dc, f_tag, RESL[r]);
                cx -= tw;
                text(dc, f_cost, C(0xe2e8f2), cx, iy + 2, tw + 2, 24, DT_LEFT | DT_SINGLELINE, v);
                cx -= lw + 4;
                text(dc, f_tag, RESCOL[r], cx, iy + 6, lw + 2, 20, DT_LEFT | DT_SINGLELINE, RESL[r]);
                cx -= 14;
            }
            float tagw = text_w(dc, f_tag, KIND[it->kind]) + 14;
            fillr(dc, x + 22, iy + 5, tagw, 18, C(0x14243a));
            text(dc, f_tag, KINDC[it->kind], x + 22, iy + 5, tagw, 18, DT_CENTER | DT_VCENTER | DT_SINGLELINE, KIND[it->kind]);
            float nx = x + 22 + tagw + 10;
            text(dc, f_item, C(0xe2e8f2), nx, iy, cx - nx - 8, 28, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, nm);
            if (eff) text(dc, f_eff, C(0x8fa3b8), nx, iy + 25, x + colw - 18 - nx, 24, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, eff);
        }
    }
    SelectObject(dc, of);
    HFONT fs[] = { f_title, f_age, f_nav, f_hint, f_card, f_item, f_eff, f_tag, f_cost, f_empty };
    for (unsigned i = 0; i < sizeof fs / sizeof fs[0]; i++) DeleteObject(fs[i]);
    GdiFlush();
    for (size_t i = 0; i < (size_t)w * h; i++) px[i] |= 0xff000000u;
    if (!s_tex || s_tw != w || s_th != h) {
        SAFE_RELEASE(s_srv); SAFE_RELEASE(s_tex);
        D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (SUCCEEDED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &s_tex)))
            ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)s_tex, NULL, &s_srv);
        s_tw = w; s_th = h;
    }
    if (s_tex) ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)s_tex, 0, NULL, bits, (UINT)w * 4, 0);
    SelectObject(dc, obm); DeleteObject(bm); DeleteDC(dc);
}

void techtree_release(void) { SAFE_RELEASE(s_srv); SAFE_RELEASE(s_tex); s_tw = s_th = 0; s_hash = 0; }

/* panel.c, on the window's picture */
void techtree_draw(int W, int H)
{
    if (!s_open) return;
    if (!mi_in_match()) { s_open = 0; return; }
    float k = H / LH;
    if (LW * k > W) k = W / LW;
    s_k = k;
    s_ox = (float)(int)((W - LW * k) / 2); s_oy = (float)(int)((H - LH * k) / 2);
    unsigned hsh = (unsigned)s_age * 31u + (unsigned)W * 7u + (unsigned)H * 13u + (unsigned)g_epoch * 101u + 1;
    if (!s_tex || hsh != s_hash) { render(W, H); s_hash = hsh; }
    if (s_srv) { RECT d = { 0, 0, s_tw, s_th }; quad_draw(s_srv, &d, NULL, s_tw, s_th, 4, W, H, NULL); }
}
