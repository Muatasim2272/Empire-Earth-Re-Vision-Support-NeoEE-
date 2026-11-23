/*
 * EE2K Renderer stage 4 - sharp text.
 *
 * The original renderer draws every word of the UI with GDI (ExtTextOutA) straight onto the back
 * buffer, once per frame. Stage 2 caught those pixels afterwards: the text was drawn on a black
 * background, so smoothed edges came out dark (black fringes on light panels, fuzzy shapes).
 *
 * Stage 4 takes the call itself. Each string is rasterised once with GDI's high-quality smoothing
 * (grayscale, or ClearType if chosen) as a coverage mask - how much of each pixel the letters cover -
 * kept in a texture atlas, and drawn as GPU quads in the requested colour. Edges blend with whatever
 * is behind them, so text is crisp and clean on dark and light panels alike, and repeated strings cost
 * almost nothing. Layout is unchanged: positions and widths still come from the game's own fonts.
 */
#include "d3d11_backend.h"
#include <stddef.h>

typedef BOOL (WINAPI *exto_a_fn)(HDC, int, int, UINT, const RECT *, LPCSTR, UINT, const INT *);
typedef BOOL (WINAPI *exto_w_fn)(HDC, int, int, UINT, const RECT *, LPCWSTR, UINT, const INT *);
typedef BOOL (WINAPI *to_w_fn)(HDC, int, int, LPCWSTR, int);
typedef HFONT (WINAPI *cf_a_fn)(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR);
static exto_a_fn real_ExtTextOutA;
static exto_w_fn real_ExtTextOutW;
static to_w_fn real_TextOutW;
static cf_a_fn real_CreateFontA;

#define ATLAS 2048
#define MAX_FONTS 128
#define CACHE_SLOTS 8192
#define MAX_KEY 512

/* ---- fonts: a smoothed twin of every font the game draws with */
typedef struct {
    LOGFONTA lf;
    HFONT hq;
    TEXTMETRICA tm;
} TFont;
static TFont fonts[MAX_FONTS];
static int nfonts;

/* ---- rasterised strings in the atlas */
typedef struct {
    DWORD hash;
    int font, wide, len, nd;
    BYTE *key;              /* string bytes + dx array */
    short ax, ay, aw, ah;   /* atlas box */
    short ox, oy;           /* atlas box relative to the text cell's top-left */
    int adv, empty;
} TEntry;
static TEntry cache[CACHE_SLOTS];
static int ncache;

static ID3D11Texture2D *atlas;
static ID3D11ShaderResourceView *atlas_srv;
static int shelf_x, shelf_y, shelf_h;

/* ---- quads of the current DC session */
typedef struct { float x, y, u, v; DWORD c; } TVert;
static TVert *verts;
static int nverts, capverts;
static ID3D11Buffer *tvb;
static UINT tvb_cap;
static int active;
static BYTE lut[256];

/* scratch DIB for rasterising */
static HDC sdc;
static HBITMAP sbmp, sold;
static DWORD *sbits;
static int sw, sh;

static void cache_reset(void)
{
    for (int i = 0; i < CACHE_SLOTS; i++) { free(cache[i].key); cache[i].key = NULL; cache[i].hash = 0; }
    ncache = 0;
    shelf_x = 8; shelf_y = 0; shelf_h = 8;          /* 8x8 white block at (0,0) for solid fills */
}

static int atlas_init(void)
{
    if (atlas) return 1;
    D3D11_TEXTURE2D_DESC td = { ATLAS, ATLAS, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &atlas))) return 0;
    ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)atlas, NULL, &atlas_srv);
    DWORD white[64];
    for (int i = 0; i < 64; i++) white[i] = 0xffffffffu;
    D3D11_BOX b = { 0, 0, 0, 8, 8, 1 };
    ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)atlas, 0, &b, white, 32, 0);
    cache_reset();
    double k = cfg.text_contrast > 0.2f ? 1.0 / cfg.text_contrast : 1.0;
    for (int i = 0; i < 256; i++) lut[i] = (BYTE)(pow(i / 255.0, k) * 255.0 + 0.5);
    return 1;
}

static int font_index(HDC dc)
{
    HFONT h = (HFONT)GetCurrentObject(dc, OBJ_FONT);
    LOGFONTA lf;
    memset(&lf, 0, sizeof lf);
    if (!h || !GetObjectA(h, sizeof lf, &lf)) return -1;
    for (int i = 0; i < nfonts; i++)
        if (!memcmp(&fonts[i].lf, &lf, sizeof lf)) return i;
    if (nfonts == MAX_FONTS) return -1;
    TFont *f = &fonts[nfonts];
    f->lf = lf;
    LOGFONTA q = lf;
    q.lfQuality = cfg.text_mode == 2 ? CLEARTYPE_QUALITY : ANTIALIASED_QUALITY;
    f->hq = CreateFontIndirectA(&q);
    if (!f->hq) return -1;
    HGDIOBJ old = SelectObject(sdc, f->hq);
    GetTextMetricsA(sdc, &f->tm);
    SelectObject(sdc, old);
    if (cfg.debug) ee_log("text font %d: %s %ld px, weight %ld", nfonts, lf.lfFaceName, lf.lfHeight, lf.lfWeight);
    return nfonts++;
}

static int scratch(int w, int h)
{
    if (sbmp && w <= sw && h <= sh) return 1;
    if (sbmp) { SelectObject(sdc, sold); DeleteObject(sbmp); sbmp = NULL; }
    int nw = w > sw ? w + 256 : sw, nh = h > sh ? h + 64 : sh;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = nw;
    bi.bmiHeader.biHeight = -nh;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    sbmp = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!sbmp) return 0;
    sbits = bits;
    sw = nw; sh = nh;
    sold = SelectObject(sdc, sbmp);
    return 1;
}

static DWORD hash_key(const BYTE *k, int n, int font, int wide)
{
    DWORD h = 2166136261u ^ (DWORD)font * 16777619u ^ (DWORD)wide;
    for (int i = 0; i < n; i++) { h ^= k[i]; h *= 16777619u; }
    return h ? h : 1;
}

/* rasterise one string into the atlas (or find it there) */
static TEntry *get_entry(int fi, int wide, const void *str, int len, const INT *dx, UINT opts, int adv)
{
    int chars = len * (wide ? 2 : 1);
    int nd = dx ? len * ((opts & ETO_PDY) ? 2 : 1) : 0;
    int klen = chars + nd * 4;
    BYTE key[MAX_KEY];
    int cacheable = klen <= MAX_KEY;
    DWORD h = 0;
    if (cacheable) {
        memcpy(key, str, (size_t)chars);
        if (nd) memcpy(key + chars, dx, (size_t)nd * 4);
        h = hash_key(key, klen, fi, wide);
        for (int i = 0, s = (int)(h % CACHE_SLOTS); i < CACHE_SLOTS; i++, s = (s + 1) % CACHE_SLOTS) {
            TEntry *e = &cache[s];
            if (!e->hash) break;
            if (e->hash == h && e->font == fi && e->wide == wide && e->len == klen && !memcmp(e->key, key, (size_t)klen)) return e;
        }
    }
    TFont *f = &fonts[fi];
    int pad = 4 + f->tm.tmOverhang + (f->lf.lfItalic ? f->tm.tmHeight / 3 : 0);
    int w = adv + 2 * pad + f->tm.tmMaxCharWidth / 2, ht = f->tm.tmHeight + 2 * pad;
    if (w > ATLAS - 16 || ht > 512 || !scratch(w, ht)) return NULL;
    for (int y = 0; y < ht; y++) memset(sbits + (size_t)y * sw, 0, (size_t)w * 4);
    HGDIOBJ old = SelectObject(sdc, f->hq);
    SetTextColor(sdc, RGB(255, 255, 255));
    SetBkMode(sdc, TRANSPARENT);
    SetTextAlign(sdc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
    UINT o = opts & (ETO_GLYPH_INDEX | ETO_RTLREADING | ETO_PDY);
    if (wide) real_ExtTextOutW(sdc, pad, pad, o, NULL, str, (UINT)len, dx);
    else real_ExtTextOutA(sdc, pad, pad, o, NULL, str, (UINT)len, dx);
    SelectObject(sdc, old);
    GdiFlush();
    int x0 = w, y0 = ht, x1 = -1, y1 = -1;
    for (int y = 0; y < ht; y++) {
        const DWORD *row = sbits + (size_t)y * sw;
        for (int x = 0; x < w; x++)
            if (row[x] & 0xffffff) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; y1 = y; }
    }
    static TEntry tmp;
    TEntry *e = &tmp;
    if (cacheable) {
        if (ncache > CACHE_SLOTS * 3 / 4) cache_reset();
        int s = (int)(h % CACHE_SLOTS);
        while (cache[s].hash) s = (s + 1) % CACHE_SLOTS;
        e = &cache[s];
        e->hash = h; e->font = fi; e->wide = wide; e->len = klen;
        e->key = malloc((size_t)klen);
        memcpy(e->key, key, (size_t)klen);
        ncache++;
    }
    e->adv = adv;
    e->empty = x1 < 0;
    if (e->empty) return e;
    int bw = x1 - x0 + 1, bh = y1 - y0 + 1;
    if (shelf_x + bw + 1 > ATLAS) { shelf_x = 0; shelf_y += shelf_h + 1; shelf_h = 0; }
    if (shelf_y + bh + 1 > ATLAS) {
        /* atlas full: start over (draws already issued keep the old contents) */
        cache_reset();
        return get_entry(fi, wide, str, len, dx, opts, adv);
    }
    e->ax = (short)shelf_x; e->ay = (short)shelf_y; e->aw = (short)bw; e->ah = (short)bh;
    e->ox = (short)(x0 - pad); e->oy = (short)(y0 - pad);
    shelf_x += bw + 1;
    if (bh > shelf_h) shelf_h = bh;
    DWORD *buf = malloc((size_t)bw * bh * 4);
    if (!buf) { e->empty = 1; return e; }
    for (int y = 0; y < bh; y++) {
        const DWORD *row = sbits + (size_t)(y0 + y) * sw + x0;
        DWORD *out = buf + (size_t)y * bw;
        for (int x = 0; x < bw; x++) {
            DWORD p = row[x], r = (p >> 16) & 255, g = (p >> 8) & 255, b = p & 255;
            DWORD m = r > g ? (r > b ? r : b) : (g > b ? g : b);
            if (cfg.text_mode == 2) out[x] = (DWORD)lut[r] | (DWORD)lut[g] << 8 | (DWORD)lut[b] << 16 | (DWORD)lut[m] << 24;
            else out[x] = 0x00ffffffu | (DWORD)lut[m] << 24;
        }
    }
    D3D11_BOX box = { (UINT)e->ax, (UINT)e->ay, 0, (UINT)(e->ax + bw), (UINT)(e->ay + bh), 1 };
    ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)atlas, 0, &box, buf, (UINT)bw * 4, 0);
    free(buf);
    return e;
}

static void push_quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, DWORD c, const RECT *clip)
{
    if (clip) {                               /* clip in screen space, keep texels aligned */
        float cx0 = (float)clip->left, cy0 = (float)clip->top, cx1 = (float)clip->right, cy1 = (float)clip->bottom;
        if (x1 <= cx0 || x0 >= cx1 || y1 <= cy0 || y0 >= cy1) return;
        float du = (u1 - u0) / (x1 - x0), dv = (v1 - v0) / (y1 - y0);
        if (x0 < cx0) { u0 += (cx0 - x0) * du; x0 = cx0; }
        if (x1 > cx1) { u1 -= (x1 - cx1) * du; x1 = cx1; }
        if (y0 < cy0) { v0 += (cy0 - y0) * dv; y0 = cy0; }
        if (y1 > cy1) { v1 -= (y1 - cy1) * dv; y1 = cy1; }
    }
    if (nverts + 6 > capverts) {
        capverts = capverts ? capverts * 2 : 6 * 512;
        verts = realloc(verts, (size_t)capverts * sizeof *verts);
    }
    TVert q[6] = { { x0, y0, u0, v0, c }, { x1, y0, u1, v0, c }, { x0, y1, u0, v1, c },
                   { x1, y0, u1, v0, c }, { x1, y1, u1, v1, c }, { x0, y1, u0, v1, c } };
    memcpy(verts + nverts, q, sizeof q);
    nverts += 6;
}

/* v2.7.2: opaque text backgrounds of this DC session; text on them keeps its colour (the
   automatic contrast only looks at what was drawn before the session). Vertex alpha 0xff marks
   text that may be lightened, 0xfe everything else. */
#define MAX_TFILL 64
static RECT tfill[MAX_TFILL];
static int ntfill, session_dark;

static void fill_rect(const RECT *r, COLORREF col, const RECT *clip)
{
    float w = 4.0f / ATLAS;                  /* middle of the white block */
    if (ntfill < MAX_TFILL) tfill[ntfill++] = *r;
    push_quad((float)r->left, (float)r->top, (float)r->right, (float)r->bottom, w, w, w, w,
              0xfe000000u | (col & 0xffffff), clip);
}

static int on_tfill(const RECT *c)
{
    RECT t;
    for (int i = 0; i < ntfill; i++) if (IntersectRect(&t, &tfill[i], c)) return 1;
    return 0;
}

static int title_seen;                  /* 3.9.6: the age name was drawn in this DC session */
static int modes_seen;                  /* 3.9.8: the game setup screen's "Game Unit Limit" was drawn */
static void text_flush(void);

/* one ExtTextOut on the game's back-buffer DC */
static BOOL draw_text(HDC dc, int x, int y, UINT opts, const RECT *rc, const void *str, UINT n, const INT *dx, int wide)
{
    int title = 0;
    if (y < 60 && n > 3 && n < 64) {            /* stage 6: the epoch name in the top bar */
        char a[80];
        if (wide) { int k = WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)str, (int)n, a, 79, NULL, NULL); a[k > 0 ? k : 0] = 0; }
        else { memcpy(a, str, n); a[n] = 0; }
        title = post_note_text(a, x, y);
    }
    if (n >= 1 && n < 16 && y > G.rt_h / 2) {    /* 3.7: the resource counters in the HUD (matchinfo.c, next-age reminder) */
        char a[20];
        if (wide) { int k = WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)str, (int)n, a, 19, NULL, NULL); a[k > 0 ? k : 0] = 0; }
        else { memcpy(a, str, n); a[n] = 0; }
        extern void mi_note_number(const char *s, int x, int y);
        mi_note_number(a, x, y);
    }
    int fi = font_index(dc);
    if (fi < 0) return FALSE;
    TEXTMETRICA tm;
    GetTextMetricsA(dc, &tm);
    int adv = 0;
    if (dx) { for (UINT i = 0; i < n; i++) adv += dx[(opts & ETO_PDY) ? i * 2 : i]; }
    else if (n) {
        SIZE sz = { 0, 0 };
        if (wide) GetTextExtentPoint32W(dc, str, (int)n, &sz); else GetTextExtentPoint32A(dc, str, (int)n, &sz);
        adv = sz.cx;
    }
    UINT ta = GetTextAlign(dc);
    if (ta & TA_UPDATECP) { POINT p; GetCurrentPositionEx(dc, &p); x = p.x; y = p.y; }
    int cx = x, cy = y;
    if ((ta & TA_CENTER) == TA_CENTER) cx = x - adv / 2;
    else if (ta & TA_RIGHT) cx = x - adv;
    if ((ta & TA_BASELINE) == TA_BASELINE) cy = y - tm.tmAscent;
    else if (ta & TA_BOTTOM) cy = y - tm.tmHeight;
    if (title) { extern void mi_note_title(int, int, int, int); mi_note_title(cx, cy, adv, tm.tmHeight); title_seen = 1; }
    if (n >= 4 && n < 24 && y > G.rt_h / 12) { /* 3.9.8: the game setup screen's labels (gamemodes.c, the Mode list) */
        char a[32];
        if (wide) { int k = WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)str, (int)n, a, 31, NULL, NULL); a[k > 0 ? k : 0] = 0; }
        else { memcpy(a, str, n); a[n] = 0; }
        extern int modes_note_text(const char *s, int x, int y, int w, int h);
        if (modes_note_text(a, cx, cy, adv, tm.tmHeight)) modes_seen = 1;
    }
    RECT clip = { 0, 0, G.rt_w, G.rt_h }, cb;
    int cbt = GetClipBox(dc, &cb);
    if (cbt > NULLREGION) IntersectRect(&clip, &clip, &cb);
    if (trace_blits_now()) {
        char s[40]; int k = 0;
        for (UINT i = 0; i < n && k < 32; i++) { int ch = wide ? ((const WCHAR *)str)[i] : ((const BYTE *)str)[i]; s[k++] = ch >= 32 && ch < 127 ? (char)ch : '?'; }
        s[k] = 0;
        ee_log("[%lu] f%lu text '%s' at %d,%d opts %x rc %ld,%ld-%ld,%ld bk %s %06lx fg %06lx clip %d %ld,%ld-%ld,%ld font %d",
               GetCurrentThreadId(), G.frames, s, cx, cy, opts, rc ? rc->left : -1, rc ? rc->top : -1, rc ? rc->right : -1,
               rc ? rc->bottom : -1, GetBkMode(dc) == OPAQUE ? "opaque" : "transp", (unsigned long)GetBkColor(dc),
               (unsigned long)GetTextColor(dc), cbt, cb.left, cb.top, cb.right, cb.bottom, fi);
    }
    RECT tclip = clip;
    if ((opts & ETO_CLIPPED) && rc) IntersectRect(&tclip, &tclip, rc);
    if ((opts & ETO_OPAQUE) && rc) fill_rect(rc, GetBkColor(dc), &clip);
    else if (GetBkMode(dc) == OPAQUE && n) {
        RECT cell = { cx, cy, cx + adv, cy + tm.tmHeight };
        fill_rect(&cell, GetBkColor(dc), &tclip);
    }
    if (n) {
        TEntry *e = get_entry(fi, wide, str, (int)n, dx, opts, adv);
        if (!e) return FALSE;
        if (!e->empty) {
            COLORREF c = GetTextColor(dc);
            {   /* v2.7.1: dark text on a message box / tooltip that now has the HUD's navy look */
                int r = GetRValue(c), g = GetGValue(c), b = GetBValue(c);
                RECT cell = { cx, cy, cx + adv, cy + tm.tmHeight };
                if (r * 30 + g * 59 + b * 11 < 100 * 100 && ui_on_parchment(&cell)) {
                    int mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
                    c = mx - mn < 40 ? RGB(236, 228, 210) : RGB(255 - (255 - r) / 3, 255 - (255 - g) / 3, 255 - (255 - b) / 3);
                }
            }
            DWORD am = 0xff000000u;
            {
                RECT cell = { cx, cy, cx + adv, cy + tm.tmHeight };
                if (on_tfill(&cell)) am = 0xfe000000u;
                else if (GetRValue(c) * 30 + GetGValue(c) * 59 + GetBValue(c) * 11 < 107 * 100) session_dark = 1;
            }
            float px = (float)(cx + e->ox), py = (float)(cy + e->oy);
            push_quad(px, py, px + e->aw, py + e->ah, (float)e->ax / ATLAS, (float)e->ay / ATLAS,
                      (float)(e->ax + e->aw) / ATLAS, (float)(e->ay + e->ah) / ATLAS, am | (c & 0xffffff), &tclip);
        }
    }
    if (ta & TA_UPDATECP) MoveToEx(dc, x + adv, y, NULL);
    return TRUE;
}

static int ours(HDC dc) { return active && dc && dc == G.bdc; }

static BOOL WINAPI my_ExtTextOutA(HDC dc, int x, int y, UINT o, const RECT *r, LPCSTR s, UINT n, const INT *dx)
{
    if (!ours(dc)) return real_ExtTextOutA(dc, x, y, o, r, s, n, dx);
    LOCK();
    BOOL ok = draw_text(dc, x, y, o, r, s, n, dx, 0);
    UNLOCK();
    return ok ? TRUE : real_ExtTextOutA(dc, x, y, o, r, s, n, dx);
}

static BOOL WINAPI my_TextOutW(HDC dc, int x, int y, LPCWSTR s, int n)
{
    if (!ours(dc) || n < 0) return real_TextOutW(dc, x, y, s, n);
    LOCK();
    BOOL ok = draw_text(dc, x, y, 0, NULL, s, (UINT)n, NULL, 1);
    UNLOCK();
    return ok ? TRUE : real_TextOutW(dc, x, y, s, n);
}

/* optional face replacement: FontReplace=Tahoma:Segoe UI,Arial:Segoe UI */
static char repl_from[8][LF_FACESIZE], repl_to[8][LF_FACESIZE];
static int nrepl;
static HFONT WINAPI my_CreateFontA(int h, int w, int e, int o, int wt, DWORD it, DWORD u, DWORD so, DWORD cs, DWORD op,
                                   DWORD cp, DWORD q, DWORD pf, LPCSTR face)
{
    if (face)
        for (int i = 0; i < nrepl; i++)
            if (!_stricmp(face, repl_from[i])) { face = repl_to[i]; break; }
    return real_CreateFontA(h, w, e, o, wt, it, u, so, cs, op, cp, q, pf, face);
}

void text_session_begin(HDC dc)
{
    (void)dc;
    nverts = 0;
    ntfill = 0;
    session_dark = 0;
    title_seen = 0;
    modes_seen = 0;
    active = cfg.text_mode != 0 && atlas;
}

void text_session_end(void)
{
    active = 0;
    if (title_seen || modes_seen) {    /* 3.9.6: the top bar's match time and next-age tooltip, over this text;
                                          3.9.8: the Mode list on the game setup screen */
        text_flush();
        if (title_seen) { extern void mi_topbar_draw(void); mi_topbar_draw(); }
        if (modes_seen) { extern void modes_draw(void); modes_draw(); }
        title_seen = modes_seen = 0;
        return;
    }
    text_flush();
}
static void text_flush(void)
{
    if (!nverts || !atlas) return;
    UINT bytes = (UINT)nverts * sizeof(TVert);
    if (!tvb || tvb_cap < bytes) {
        SAFE_RELEASE(tvb);
        tvb_cap = bytes * 2 > (1u << 20) ? bytes * 2 : (1u << 20);
        D3D11_BUFFER_DESC bd = { tvb_cap, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
        if (FAILED(ID3D11Device_CreateBuffer(G.dev, &bd, NULL, &tvb))) { tvb = NULL; return; }
    }
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ID3D11DeviceContext_Map(G.ctx, (ID3D11Resource *)tvb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) return;
    memcpy(m.pData, verts, bytes);
    ID3D11DeviceContext_Unmap(G.ctx, (ID3D11Resource *)tvb, 0);
    text_draw_batch(tvb, (UINT)nverts, atlas_srv, session_dark);
    nverts = 0;
}

void text_init(HMODULE base)
{
    if (!cfg.text_mode && !cfg.font_replace[0]) return;
    HMODULE gdi = GetModuleHandleA("gdi32.dll");
    real_ExtTextOutA = (exto_a_fn)GetProcAddress(gdi, "ExtTextOutA");
    real_ExtTextOutW = (exto_w_fn)GetProcAddress(gdi, "ExtTextOutW");
    real_TextOutW = (to_w_fn)GetProcAddress(gdi, "TextOutW");
    real_CreateFontA = (cf_a_fn)GetProcAddress(gdi, "CreateFontA");
    if (cfg.font_replace[0]) {
        char buf[256];
        snprintf(buf, sizeof buf, "%s", cfg.font_replace);
        for (char *tok = strtok(buf, ","); tok && nrepl < 8; tok = strtok(NULL, ",")) {
            char *c = strchr(tok, ':');
            if (!c) continue;
            *c = 0;
            while (*tok == ' ') tok++;
            snprintf(repl_from[nrepl], LF_FACESIZE, "%s", tok);
            snprintf(repl_to[nrepl], LF_FACESIZE, "%s", c + 1);
            nrepl++;
        }
        int n = ee_patch_iat(GetModuleHandleA("Low-Level Engine.dll"), "GDI32.dll", "CreateFontA", (void *)my_CreateFontA) +
                ee_patch_iat(GetModuleHandleA(NULL), "gdi32.dll", "CreateFontA", (void *)my_CreateFontA);
        ee_log("font replacement: %d rules, %d imports", nrepl, n);
    }
    if (!cfg.text_mode) return;
    sdc = CreateCompatibleDC(NULL);
    if (!sdc || !atlas_init()) { ee_log("sharp text unavailable"); cfg.text_mode = 0; return; }
    int n = ee_patch_iat(base, "GDI32.dll", "ExtTextOutA", (void *)my_ExtTextOutA) +
            ee_patch_iat(GetModuleHandleA(NULL), "gdi32.dll", "TextOutW", (void *)my_TextOutW);
    ee_log("sharp text: %s, contrast %.2f (%d text calls redirected)", cfg.text_mode == 2 ? "ClearType" : "smooth",
           cfg.text_contrast, n);
}
