/* net.c - Re-Vision 3.4: multiplayer helpers
 *
 * 1. Who is the host. The game's network plugin "TCP Protocol.dll" does all of the game's own
 *    connections. Its Winsock imports (listen, accept, connect, closesocket) are pointed here, so
 *    Re-Vision knows when this PC hosts a game (it listens; only NPIMPublish, the host's call,
 *    makes listening sockets) and when it plays as a client (it connected to a host). Nothing is
 *    changed in what the plugin does. The same works for any build of the plugin (NeoEE too).
 *
 * 2. The router. While this PC hosts, Re-Vision asks the router (UPnP Internet Gateway Device) to
 *    forward the game's ports to it: TCP and UDP 33334 and 33335 (the game) and 33336 (the room
 *    before the start on LAN and Direct Connect), the ones the host listens on.
 *    The mapping has a lease of one hour and is renewed while hosting, and removed when hosting
 *    ends (a crash leaves it for an hour at most). A short message on the screen says whether it
 *    worked, with the internet address players can join by IP; when the router is itself behind
 *    another router or the provider's network (CGNAT), it says so.
 *    [Network] AutoOpenPort=0 turns this off.
 *
 * 3. A message line at the top of the screen (toast) for these notices and for the host's game
 *    speed changes (matchinfo.c).
 */
#define CINTERFACE
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include "d3d11_backend.h"
#include <math.h>
#include <stdlib.h>
#include <ctype.h>

/* ------------------------------------------------------------------ the toast */
static CRITICAL_SECTION s_cs;
static int s_cs_ok;
static void lock(void) { if (!s_cs_ok) { InitializeCriticalSection(&s_cs); s_cs_ok = 1; } EnterCriticalSection(&s_cs); }
static void unlock(void) { LeaveCriticalSection(&s_cs); }

static wchar_t s_toast[2][160];
static double s_toast_until;
static unsigned s_toast_id;
static HANDLE s_toast_ev;
static DWORD WINAPI toast_thread(void *arg);

void toast_show(const wchar_t *line1, const wchar_t *line2, double ms)
{
    lock();
    wcsncpy(s_toast[0], line1 ? line1 : L"", 159); s_toast[0][159] = 0;
    wcsncpy(s_toast[1], line2 ? line2 : L"", 159); s_toast[1][159] = 0;
    s_toast_until = ee_now() + ms;
    s_toast_id++;
    if (!s_toast_ev) {
        s_toast_ev = CreateEventA(NULL, FALSE, FALSE, NULL);
        HANDLE t = CreateThread(NULL, 0, toast_thread, NULL, 0, NULL);
        if (t) CloseHandle(t);
    }
    unlock();
    SetEvent(s_toast_ev);
    char a[200], b[200];
    WideCharToMultiByte(CP_UTF8, 0, s_toast[0], -1, a, sizeof a, NULL, NULL);
    WideCharToMultiByte(CP_UTF8, 0, s_toast[1], -1, b, sizeof b, NULL, NULL);
    ee_log("notice: %s%s%s", a, b[0] ? " / " : "", b);
}

/* The notice is a small window of its own above the game's window (a layered, click-through
   window that never takes the focus). The game's multiplayer room is drawn with plain Windows
   drawing over the game's picture, so a notice drawn into the picture would not be seen there. */
/* 3.9.9: sized to its text, rounded corners, a little smaller */
static float corner_cover(int x, int y, int w, int h, float r)        /* 0..1: inside the rounded rectangle */
{
    float cx = x + 0.5f, cy = y + 0.5f, dx = 0, dy = 0;
    if (cx < r) dx = r - cx; else if (cx > w - r) dx = cx - (w - r);
    if (cy < r) dy = r - cy; else if (cy > h - r) dy = cy - (h - r);
    if (dx <= 0 || dy <= 0) return 1.0f;
    float d = sqrtf(dx * dx + dy * dy) - r;                           /* < 0 inside */
    return d <= -0.5f ? 1.0f : d >= 0.5f ? 0.0f : 0.5f - d;
}
static DWORD *toast_pixels(float k, const wchar_t *l1, const wchar_t *l2, int *pw, int *ph, HDC dc, HBITMAP *pbm)
{
    int two = l2[0] != 0;
    HFONT f1 = CreateFontW(-(int)(20 * k), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HFONT f2 = CreateFontW(-(int)(17 * k), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    SIZE s1 = { 0, 0 }, s2 = { 0, 0 };
    HGDIOBJ of = SelectObject(dc, f1);
    GetTextExtentPoint32W(dc, l1, (int)wcslen(l1), &s1);
    SelectObject(dc, f2);
    if (two) GetTextExtentPoint32W(dc, l2, (int)wcslen(l2), &s2);
    SelectObject(dc, of);
    int tw = (s1.cx > s2.cx ? s1.cx : s2.cx) + (int)(56 * k);
    if (tw < (int)(360 * k)) tw = (int)(360 * k);
    if (tw > (int)(1100 * k)) tw = (int)(1100 * k);
    tw &= ~1;
    int th = (int)((two ? 64 : 40) * k);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = tw; bi.bmiHeader.biHeight = -th;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bm) { DeleteObject(f1); DeleteObject(f2); return NULL; }
    SelectObject(dc, bm);
    memset(bits, 0, (size_t)tw * th * 4);
    SetBkMode(dc, TRANSPARENT);
    /* the two lines in different colours: each drawn into its own channel (red = line 1, green = line 2) */
    of = SelectObject(dc, f1);
    SetTextColor(dc, RGB(255, 0, 0));
    RECT r1 = { (LONG)(14 * k), (LONG)(6 * k), tw - (LONG)(14 * k), (LONG)(two ? 34 * k : th - 6 * k) };
    DrawTextW(dc, l1, -1, &r1, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    if (two) {
        SelectObject(dc, f2);
        SetTextColor(dc, RGB(0, 255, 0));
        RECT r2 = { (LONG)(14 * k), (LONG)(33 * k), tw - (LONG)(14 * k), (LONG)(58 * k) };
        DrawTextW(dc, l2, -1, &r2, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
    GdiFlush();
    SelectObject(dc, of); DeleteObject(f1); DeleteObject(f2);
    DWORD *px = bits;
    float rad = 12 * k, e = k >= 0.75f ? 2.0f : 1.0f;
    for (int y = 0; y < th; y++)
        for (int x = 0; x < tw; x++) {
            DWORD c = px[y * tw + x];
            int a1 = c >> 16 & 255, a2 = c >> 8 & 255;
            float out = corner_cover(x, y, tw, th, rad);
            if (out <= 0) { px[y * tw + x] = 0; continue; }
            /* the edge: inside the outer shape but not the one e pixels in */
            float in = (x >= e && y >= e && x < tw - e && y < th - e) ? corner_cover((int)(x - e), (int)(y - e), (int)(tw - 2 * e), (int)(th - 2 * e), rad - e) : 0.0f;
            float edge = 1.0f - in;
            int R = (int)(10 + (0x5d - 10) * edge), Gc = (int)(20 + (0xc8 - 20) * edge), B = (int)(36 + (0xd2 - 36) * edge);
            int A = (int)(238 + (245 - 238) * edge);
            R += (0xff - R) * a1 / 255; Gc += (0xff - Gc) * a1 / 255; B += (0xff - B) * a1 / 255;      /* line 1 white */
            R += (0xb8 - R) * a2 / 255; Gc += (0xd4 - Gc) * a2 / 255; B += (0xe6 - B) * a2 / 255;      /* line 2 light grey-cyan */
            A += (255 - A) * (a1 > a2 ? a1 : a2) / 255;
            A = (int)(A * out);
            /* premultiplied, as layered windows want it */
            px[y * tw + x] = (DWORD)A << 24 | (DWORD)(R * A / 255) << 16 | (DWORD)(Gc * A / 255) << 8 | (DWORD)(B * A / 255);
        }
    *pw = tw; *ph = th; *pbm = bm;
    return px;
}

extern HWND g_panel_hwnd;
static DWORD WINAPI toast_thread(void *arg)
{
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"ReVisionNotice";
    RegisterClassExW(&wc);
    HWND w = NULL;
    unsigned shown = ~0u;
    int visible = 0;
    for (;;) {
        MsgWaitForMultipleObjects(1, &s_toast_ev, FALSE, 250, QS_ALLINPUT);
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        HWND game = g_panel_hwnd, fg = GetForegroundWindow();
        DWORD fpid = 0;
        if (fg) GetWindowThreadProcessId(fg, &fpid);
        if (fg && fpid == GetCurrentProcessId() && fg != w) game = fg;     /* the multiplayer room is a window of its own */
        else if (fg != game) game = NULL;                                  /* another program is in front: no notice */
        lock();
        wchar_t l1[160], l2[160];
        wcscpy(l1, s_toast[0]); wcscpy(l2, s_toast[1]);
        unsigned id = s_toast_id;
        int want = ee_now() < s_toast_until;
        unlock();
        RECT cr;
        if (want && (!game || !IsWindowVisible(game) || IsIconic(game) || !GetClientRect(game, &cr))) want = 0;
        if (!want) {
            if (visible && w) { ShowWindow(w, SW_HIDE); visible = 0; }
            continue;
        }
        if (!w) {
            w = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                                L"ReVisionNotice", L"Re-Vision", WS_POPUP, 0, 0, 10, 10, game, NULL, wc.hInstance, NULL);
            if (!w) continue;
        }
        if (id != shown || !visible) {
            shown = id;
            float k = (cr.bottom - cr.top) / 1440.0f;
            if (k < 0.5f) k = 0.5f;
            HDC sdc = GetDC(NULL), mdc = CreateCompatibleDC(sdc);
            HBITMAP bm = NULL;
            int tw, th;
            if (toast_pixels(k, l1, l2, &tw, &th, mdc, &bm)) {
                POINT org = { (cr.right - tw) / 2, (LONG)(70 * k) };
                ClientToScreen(game, &org);
                POINT src = { 0, 0 };
                SIZE sz = { tw, th };
                BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
                UpdateLayeredWindow(w, sdc, &org, &sz, mdc, &src, 0, &bf, ULW_ALPHA);
                SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
                visible = 1;
                DeleteObject(bm);
            }
            DeleteDC(mdc); ReleaseDC(NULL, sdc);
        }
    }
    return 0;
}

void toast_release(void) { }
void toast_draw(int W, int H) { (void)W; (void)H; }

/* ------------------------------------------------------------------ the game's sockets */
/* Two parts of the game use the network:
 *   "TCP Protocol.dll" (Winsock 2): the game itself - the host listens on TCP 33334 / 33335 and
 *       UDP 33334, the clients connect to it;
 *   Empire Earth.exe (wsock32, the WON lobby code): the game room before the start - on a LAN or
 *       Direct Connect game the host runs the room on TCP / UDP 33336.
 * Both are watched; only the plugin's own connections make this PC a client (the lobby
 * connection of an internet lobby may stay open while playing single player). */
#define MAXS 64
enum { K_LISTEN = 1, K_ACCEPTED = 2, K_OUT = 3 };
typedef struct { SOCKET s; int kind; int port; int mod; } Sock;     /* mod: 0 the plugin, 1 the exe */
static Sock s_socks[MAXS];
static int s_nsock;
static int (WINAPI *r_listen)(SOCKET, int);
static SOCKET (WINAPI *r_accept)(SOCKET, struct sockaddr *, int *);
static int (WINAPI *r_connect)(SOCKET, const struct sockaddr *, int);
static int (WINAPI *r_closesocket)(SOCKET);

static volatile LONG s_mode;                 /* 0 not known, 1 single player, 2 multiplayer host, 3 multiplayer client */
static volatile LONG s_mp;                   /* 3.9.4: see net_role */
static void add_sock(SOCKET s, int kind, int port, int mod)
{
    lock();
    int i;
    for (i = 0; i < s_nsock && s_socks[i].s != s; i++) ;
    if (i == s_nsock && s_nsock < MAXS) s_nsock++;
    if (i < MAXS) { s_socks[i].s = s; s_socks[i].kind = kind; s_socks[i].port = port; s_socks[i].mod = mod; }
    if (mod) s_mp = 1;                       /* 3.9.4: the game's lobby code: a network game */
    unlock();
}
static int is_listening(SOCKET s)
{
    int r = 0;
    lock();
    for (int i = 0; i < s_nsock; i++) if (s_socks[i].s == s && s_socks[i].kind == K_LISTEN) r = 1;
    unlock();
    return r;
}
static const char *mod_name(int mod) { return mod ? "lobby" : "game"; }

static int do_listen(SOCKET s, int backlog, int mod)
{
    int r = r_listen(s, backlog);
    int err = WSAGetLastError();
    if (r == 0) {
        struct sockaddr_in a;
        int n = sizeof a;
        int port = !getsockname(s, (struct sockaddr *)&a, &n) && a.sin_family == AF_INET ? ntohs(a.sin_port) : 0;
        add_sock(s, K_LISTEN, port, mod);
        ee_log("network: the %s listens on TCP %d (a hosted or a single-player game)", mod_name(mod), port);
    }
    WSASetLastError(err);
    return r;
}
static SOCKET do_accept(SOCKET s, struct sockaddr *addr, int *len, int mod)
{
    SOCKET c = r_accept(s, addr, len);
    int err = WSAGetLastError();
    if (c != INVALID_SOCKET && is_listening(s)) {
        add_sock(c, K_ACCEPTED, 0, mod);
        static int said;
        if (said++ < 20) ee_log("network: the %s accepted a player", mod_name(mod));
    }
    WSASetLastError(err);
    return c;
}
static int do_connect(SOCKET s, const struct sockaddr *a, int len, int mod)
{
    int r = r_connect(s, a, len);
    int err = WSAGetLastError();
    int type = 0, tl = sizeof type;
    if ((r == 0 || err == WSAEWOULDBLOCK) && !getsockopt(s, SOL_SOCKET, SO_TYPE, (char *)&type, &tl) && type == SOCK_STREAM &&
        a && a->sa_family == AF_INET) {
        const struct sockaddr_in *in = (const struct sockaddr_in *)a;
        add_sock(s, K_OUT, ntohs(in->sin_port), mod);
        if (mod && s_mode == 1) s_mode = 0;      /* 3.7: the online lobby: not single player any more */
        ee_log("network: the %s connects to %s:%d", mod_name(mod), inet_ntoa(in->sin_addr), ntohs(in->sin_port));
    }
    WSASetLastError(err);
    return r;
}
static int do_close(SOCKET s)
{
    lock();
    for (int i = 0; i < s_nsock; i++)
        if (s_socks[i].s == s) { s_socks[i] = s_socks[--s_nsock]; break; }

    unlock();
    return r_closesocket(s);
}
static int WINAPI p_listen(SOCKET s, int b) { return do_listen(s, b, 0); }
static int WINAPI x_listen(SOCKET s, int b) { return do_listen(s, b, 1); }
static SOCKET WINAPI p_accept(SOCKET s, struct sockaddr *a, int *l) { return do_accept(s, a, l, 0); }
static SOCKET WINAPI x_accept(SOCKET s, struct sockaddr *a, int *l) { return do_accept(s, a, l, 1); }
static int WINAPI p_connect(SOCKET s, const struct sockaddr *a, int l) { return do_connect(s, a, l, 0); }
static int WINAPI x_connect(SOCKET s, const struct sockaddr *a, int l) { return do_connect(s, a, l, 1); }
static int WINAPI h_closesocket(SOCKET s) { return do_close(s); }

/* 3.7: single player or multiplayer. A single-player game listens on the game's TCP port too (the game runs
   its own little server), which looked like hosting: the router port was opened and the "Hosting" notice
   came in single player. The game's own buttons tell the two apart: the Execute of its "activate single
   player / multiplayer server / client" events (vtable slot 1, thiscall, 2 arguments) is watched. */
typedef int (__attribute__((thiscall)) *act_fn)(void *, DWORD, DWORD);
static act_fn o_act[3];
static int __attribute__((thiscall)) act_sp(void *t, DWORD a, DWORD b) { if (s_mode != 1) ee_log("network: single player"); s_mode = 1; return o_act[0](t, a, b); }
static int __attribute__((thiscall)) act_mps(void *t, DWORD a, DWORD b) { if (s_mode != 2) ee_log("network: multiplayer (host)"); s_mode = 2; return o_act[1](t, a, b); }
static int __attribute__((thiscall)) act_mpc(void *t, DWORD a, DWORD b) { if (s_mode != 3) ee_log("network: multiplayer (join)"); s_mode = 3; return o_act[2](t, a, b); }
static void hook_mode(void)
{
    static int done;
    if (done++) return;
    static const DWORD vt[3] = { 0x8311b8, 0x824c44, 0x824c58 }, fn[3] = { 0x5cecd9, 0x5ce4bd, 0x5ceb65 };
    void *repl[3] = { (void *)act_sp, (void *)act_mps, (void *)act_mpc };
    for (int i = 0; i < 3; i++) if (*(DWORD *)(vt[i] + 4) != fn[i]) { ee_log("network: game mode not watched (another game build)"); return; }
    for (int i = 0; i < 3; i++) {
        DWORD old;
        void **slot = (void **)(vt[i] + 4);
        if (!VirtualProtect(slot, 4, PAGE_EXECUTE_READWRITE, &old)) return;
        o_act[i] = (act_fn)*slot;
        *slot = repl[i];
        VirtualProtect(slot, 4, old, &old);
    }
}

/* 0 = no network game, 1 = this PC hosts, 2 = this PC is a client.
   3.9.4: a single-player game runs its own little server too (the game's network plugin listens on its TCP
   port), and the game's single-player / multiplayer buttons are not seen on every way into a game (Load,
   Random Map, the LAN room ...). What sets a network game apart is the game's lobby code: the LAN and
   Direct Connect room and the online lobby make their own connections (TCP 33336, the lobby server).
   s_mp is set by those and stays until the game has had no connection for 30 seconds (the match is over). */
static volatile LONG s_mp;
int net_role(void)
{
    int listen = 0, joined = 0, out = 0, lobby = 0, any = 0;
    lock();
    for (int i = 0; i < s_nsock; i++) {
        if (s_socks[i].mod) lobby++;
        if (s_socks[i].kind == K_LISTEN) listen++;
        else if (s_socks[i].kind == K_ACCEPTED && !s_socks[i].mod) joined++;
        else if (s_socks[i].kind == K_OUT && !s_socks[i].mod) out++;
        any++;
    }
    static double empty_since;               /* between the room and the match there may be a moment with none */
    if (lobby) s_mp = 1;
    if (any) empty_since = 0;
    else if (!empty_since) empty_since = ee_now();
    else if (s_mp && ee_now() - empty_since > 30000.0) s_mp = 0;
    int mp = s_mp || s_mode == 2 || s_mode == 3;
    unlock();
    if (joined) return 1;
    if (listen && mp) return 1;
    if (out && mp) return 2;
    return 0;
}
static int hosting_ports(int *ports, int max)
{
    int n = 0;
    lock();
    for (int i = 0; i < s_nsock && n < max; i++)
        if (s_socks[i].kind == K_LISTEN && s_socks[i].port > 0) {
            int dup = 0;
            for (int j = 0; j < n; j++) if (ports[j] == s_socks[i].port) dup = 1;
            if (!dup) ports[n++] = s_socks[i].port;
        }
    unlock();
    return n;
}

/* point every import slot of module m that holds the function "real" at "repl" (Winsock is often
   imported by ordinal, so the slots are found by the address they hold, not by name) */
static int patch_slots(HMODULE m, void *real, void *repl)
{
    BYTE *b = (BYTE *)m;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    int n = 0;
    if (!dir.VirtualAddress || !real) return 0;
    for (IMAGE_IMPORT_DESCRIPTOR *imp = (IMAGE_IMPORT_DESCRIPTOR *)(b + dir.VirtualAddress); imp->Name; imp++)
        for (IMAGE_THUNK_DATA *t = (IMAGE_THUNK_DATA *)(b + imp->FirstThunk); t->u1.Function; t++)
            if ((void *)t->u1.Function == real) {
                DWORD old;
                VirtualProtect(&t->u1.Function, sizeof(void *), PAGE_READWRITE, &old);
                t->u1.Function = (ULONG_PTR)repl;
                VirtualProtect(&t->u1.Function, sizeof(void *), old, &old);
                n++;
            }
    return n;
}
static int hook_module(HMODULE m, int mod)
{
    HMODULE ws[2] = { GetModuleHandleA("ws2_32.dll"), GetModuleHandleA("wsock32.dll") };
    int n = 0;
    for (int i = 0; i < 2; i++) {
        if (!ws[i]) continue;
        n += patch_slots(m, (void *)GetProcAddress(ws[i], "listen"), mod ? (void *)x_listen : (void *)p_listen);
        n += patch_slots(m, (void *)GetProcAddress(ws[i], "accept"), mod ? (void *)x_accept : (void *)p_accept);
        n += patch_slots(m, (void *)GetProcAddress(ws[i], "connect"), mod ? (void *)x_connect : (void *)p_connect);
        n += patch_slots(m, (void *)GetProcAddress(ws[i], "closesocket"), (void *)h_closesocket);
    }
    return n;
}

/* 3.9.5: NeoEE's "RIP hosting". NeoEE's network plugin calls neoee.dll's punch_hole each time the game opens its
   port - also for a single-player game, which opens it for its own little server. punch_hole asks NeoEE's server
   whether the port is reachable from the internet and, when it is not, waits for the time-outs, tries UPnP and
   punches holes, all on the game's main thread: the game stood still for 10-20 seconds when a single-player game
   started. In single player (see net_role) the call is skipped; in a network game it runs as before.
   (The plugin finds punch_hole with GetProcAddress, so the entry in neoee.dll's export table is pointed here.)
   [Network] NeoEESinglePlayerCheck=1 lets it run in single player too. */
typedef int (__cdecl *punch_fn)(void *);
static punch_fn o_punch;
/* What punch_hole does besides the check: it binds the game's socket (the plugin left that call to it). In single
   player that is done here, as the game itself did before NeoEE: to the port the game asked for, which is in the
   plugin's own stack frame (sockaddr_in at ebp-0x18: NeoEE's TCP Protocol.dll, its stub in section .neoee calls
   punch_hole with the socket; both are checked byte by byte first). */
static int bind_as_the_game(SOCKET s, DWORD stub_ebp)
{
    HMODULE tcp = GetModuleHandleA("TCP Protocol.dll");
    if (!tcp || !stub_ebp || IsBadReadPtr((void *)(UINT_PTR)stub_ebp, 4)) return 0;
    const BYTE *b = (const BYTE *)tcp;
    static const BYTE k1[4] = { 0x66, 0x89, 0x45, 0xea }, k2[8] = { 0x60, 0x9c, 0x89, 0xf0, 0x55, 0x89, 0xe5, 0x83 };
    if (IsBadReadPtr(b + 0x9000, 8) || memcmp(b + 0x22d4, k1, 4) || b[0x22eb] != 0xe9 || memcmp(b + 0x9000, k2, 8)) return 0;
    DWORD pebp = *(DWORD *)(UINT_PTR)stub_ebp;            /* the stub saved the plugin's ebp ("push ebp") */
    if (!pebp || IsBadReadPtr((void *)(UINT_PTR)(pebp - 0x18), 16)) return 0;
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET;
    sa.sin_port = *(const WORD *)(UINT_PTR)(pebp - 0x16);
    if (bind(s, (struct sockaddr *)&sa, sizeof sa)) { ee_log("network: binding the single-player game's port %d failed (%d)", ntohs(sa.sin_port), WSAGetLastError()); return 0; }
    return 1;
}
__attribute__((optimize("no-omit-frame-pointer"), noinline)) static int __cdecl rv_punch(void *a)
{
    DWORD stub_ebp = *(DWORD *)__builtin_frame_address(0);  /* our caller's (the stub's) ebp */
    if (!s_mp && s_mode != 2 && s_mode != 3 && bind_as_the_game((SOCKET)(UINT_PTR)a, stub_ebp)) {
        ee_log("network: NeoEE's port check skipped (single player)");
        return 0;
    }
    ee_log("network: NeoEE's port check (a network game)");
    return o_punch(a);
}
/* NeoEE's plugin may load neoee.dll just for the call (LoadLibrary, GetProcAddress, call, FreeLibrary) through the
   game's own import of GetProcAddress: that import is watched too */
static FARPROC WINAPI rv_gpa(HMODULE m, LPCSTR n)
{
    FARPROC f = GetProcAddress(m, n);
    if (f && ((UINT_PTR)n >> 16) && !strcmp(n, "punch_hole") && (void *)f != (void *)rv_punch) { o_punch = (punch_fn)(void *)f; return (FARPROC)(void *)rv_punch; }
    return f;
}
static void hook_neoee(void)
{
    static int done, gpa_done;
    char ini[MAX_PATH];
    if (!gpa_done) {
        gpa_done = 1;
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        if (GetPrivateProfileIntA("Network", "NeoEESinglePlayerCheck", 0, ini)) { done = 1; return; }
        if (strstr(ee_regkey(), "\\Neo\\")) {
            void *real = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetProcAddress");
            int n = patch_slots(GetModuleHandleA(NULL), real, (void *)rv_gpa);
            ee_log("network: NeoEE's port check: the game's GetProcAddress watched (%d)", n);
        }
    }
    if (done) return;
    HMODULE m = GetModuleHandleA("neoee.dll");
    if (!m) return;
    done = 1;
    BYTE *b = (BYTE *)m;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dd.VirtualAddress) return;
    IMAGE_EXPORT_DIRECTORY *ed = (IMAGE_EXPORT_DIRECTORY *)(b + dd.VirtualAddress);
    DWORD *names = (DWORD *)(b + ed->AddressOfNames), *funcs = (DWORD *)(b + ed->AddressOfFunctions);
    WORD *ords = (WORD *)(b + ed->AddressOfNameOrdinals);
    for (DWORD i = 0; i < ed->NumberOfNames; i++) {
        if (strcmp((const char *)(b + names[i]), "punch_hole")) continue;
        DWORD *slot = &funcs[ords[i]], old;
        o_punch = (punch_fn)(void *)(b + *slot);
        if (!VirtualProtect(slot, 4, PAGE_READWRITE, &old)) return;
        *slot = (DWORD)((UINT_PTR)(void *)rv_punch - (UINT_PTR)b);
        VirtualProtect(slot, 4, old, &old);
        ee_log("network: NeoEE's port check is skipped in single player");
        return;
    }
}

static int s_hooked_exe, s_hooked_plugin;
static void hook_network(void)
{
    hook_mode();                             /* 3.7 */
    hook_neoee();                            /* 3.9.5 */
    if (s_hooked_exe && s_hooked_plugin) return;
    HMODULE ws = GetModuleHandleA("ws2_32.dll");
    if (!ws) return;
    if (!r_listen) {
        r_listen = (void *)GetProcAddress(ws, "listen");
        r_accept = (void *)GetProcAddress(ws, "accept");
        r_connect = (void *)GetProcAddress(ws, "connect");
        r_closesocket = (void *)GetProcAddress(ws, "closesocket");
        if (!r_listen || !r_accept || !r_connect || !r_closesocket) { s_hooked_exe = s_hooked_plugin = 1; ee_log("network: Winsock functions not found"); return; }
    }
    if (!s_hooked_exe && GetModuleHandleA("wsock32.dll")) {
        s_hooked_exe = 1;
        ee_log("network: watching the game's lobby code (%d calls)", hook_module(GetModuleHandleA(NULL), 1));
    }
    HMODULE m = GetModuleHandleA("TCP Protocol.dll");
    if (!s_hooked_plugin && m) {
        s_hooked_plugin = 1;
        ee_log("network: watching the game's network plugin (%d calls)", hook_module(m, 0));
    }
}

/* ------------------------------------------------------------------ UPnP: ask the router to forward the ports */
static int cfg_auto_port = -1;
static char cfg_gateway[256];            /* [Network] UPnPGateway: a device description URL (tests, unusual routers) */

typedef struct { char host[128]; int port; char path[384]; } Url;
static int parse_url(const char *u, Url *o)
{
    memset(o, 0, sizeof *o);
    if (_strnicmp(u, "http://", 7)) return 0;
    u += 7;
    const char *e = u;
    while (*e && *e != '/' && *e != ':') e++;
    size_t hl = (size_t)(e - u);
    if (!hl || hl >= sizeof o->host) return 0;
    memcpy(o->host, u, hl);
    o->port = 80;
    if (*e == ':') { o->port = atoi(e + 1); while (*e && *e != '/') e++; }
    snprintf(o->path, sizeof o->path, "%s", *e ? e : "/");
    return o->port > 0;
}

/* one HTTP exchange; returns the status code (0 = no answer); the body goes to out */
static int http(const Url *u, const char *method, const char *soap_action, const char *body, char *out, int outsz, char *local_ip)
{
    struct addrinfo hints, *ai = NULL;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    char ps[16];
    snprintf(ps, sizeof ps, "%d", u->port);
    if (getaddrinfo(u->host, ps, &hints, &ai) || !ai) return 0;
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET) { freeaddrinfo(ai); return 0; }
    DWORD to = 4000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&to, sizeof to);
    int ok = connect(s, ai->ai_addr, (int)ai->ai_addrlen) == 0;
    freeaddrinfo(ai);
    if (!ok) { closesocket(s); return 0; }
    if (local_ip) {
        struct sockaddr_in la;
        int n = sizeof la;
        if (!getsockname(s, (struct sockaddr *)&la, &n)) snprintf(local_ip, 16, "%s", inet_ntoa(la.sin_addr));
    }
    static char req[4096];
    int bl = body ? (int)strlen(body) : 0;
    int n = snprintf(req, sizeof req, "%s %s HTTP/1.1\r\nHost: %s:%d\r\nConnection: close\r\nUser-Agent: Windows UPnP/1.0 Re-Vision/3.4\r\n",
                     method, u->path, u->host, u->port);
    if (soap_action)
        n += snprintf(req + n, sizeof req - n, "Content-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"%s\"\r\nContent-Length: %d\r\n",
                      soap_action, bl);
    n += snprintf(req + n, sizeof req - n, "\r\n");
    int sent = send(s, req, n, 0) == n && (!bl || send(s, body, bl, 0) == bl);
    int got = 0;
    while (sent && got < outsz - 1) {
        int r = recv(s, out + got, outsz - 1 - got, 0);
        if (r <= 0) break;
        got += r;
    }
    out[got] = 0;
    closesocket(s);
    int code = 0;
    if (got > 12 && !_strnicmp(out, "HTTP/", 5)) code = atoi(strchr(out, ' ') ? strchr(out, ' ') + 1 : out);
    char *b = strstr(out, "\r\n\r\n");
    if (b) memmove(out, b + 4, strlen(b + 4) + 1);
    return code;
}

/* the text of the first <tag>...</tag> or <ns:tag>...</ns:tag> at or after p */
static const char *xml_tag(const char *p, const char *tag, char *val, int vs)
{
    size_t tl = strlen(tag);
    for (const char *q = p; (q = strstr(q, tag)); q += tl) {
        if (q[tl] != '>' || q == p) continue;
        const char *c = q - 1;
        if (*c == ':') { c--; while (c > p && (isalnum((unsigned char)*c) || *c == '_' || *c == '-')) c--; }
        if (*c != '<') continue;
        const char *v = q + tl + 1;
        const char *end = strstr(v, "</");
        if (!end) return NULL;
        int l = (int)(end - v);
        if (l >= vs) l = vs - 1;
        memcpy(val, v, (size_t)l);
        val[l] = 0;
        while (l > 0 && isspace((unsigned char)val[l - 1])) val[--l] = 0;
        int s0 = 0;
        while (isspace((unsigned char)val[s0])) s0++;
        if (s0) memmove(val, val + s0, strlen(val + s0) + 1);
        return end;
    }
    return NULL;
}

typedef struct { Url ctrl; char service[160]; char local_ip[16]; int ok; } Gateway;
static Gateway s_gw;

static int try_description(const char *location, Gateway *g)
{
    static char body[65536];
    Url u;
    if (!parse_url(location, &u)) return 0;
    memset(g, 0, sizeof *g);
    if (http(&u, "GET", NULL, NULL, body, sizeof body, g->local_ip) != 200) return 0;
    char base[256] = { 0 };
    xml_tag(body, "URLBase", base, sizeof base);
    static const char *want[2] = { "WANIPConnection", "WANPPPConnection" };
    for (int w = 0; w < 2; w++) {
        for (const char *p = body; (p = strstr(p, "<serviceType>")); p++) {
            char st[160], cu[256];
            if (!xml_tag(p, "serviceType", st, sizeof st) || !strstr(st, want[w])) continue;
            const char *svc_end = strstr(p, "</service>");
            if (!xml_tag(p, "controlURL", cu, sizeof cu)) continue;
            const char *cpos = strstr(p, "<controlURL>");
            if (svc_end && cpos && cpos > svc_end) continue;
            char full[512];
            if (!_strnicmp(cu, "http://", 7)) snprintf(full, sizeof full, "%s", cu);
            else {
                Url b;
                if (!base[0] || !parse_url(base, &b)) b = u;
                if (cu[0] == '/') snprintf(full, sizeof full, "http://%s:%d%s", b.host, b.port, cu);
                else snprintf(full, sizeof full, "http://%s:%d/%s", b.host, b.port, cu);
            }
            if (!parse_url(full, &g->ctrl)) continue;
            snprintf(g->service, sizeof g->service, "%s", st);
            g->ok = 1;
            return 1;
        }
    }
    return 0;
}

static int discover(Gateway *g)
{
    if (cfg_gateway[0]) return try_description(cfg_gateway, g);
    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == INVALID_SOCKET) return 0;
    int ttl = 2;
    setsockopt(s, IPPROTO_IP, IP_MULTICAST_TTL, (const char *)&ttl, sizeof ttl);
    struct sockaddr_in to;
    memset(&to, 0, sizeof to);
    to.sin_family = AF_INET; to.sin_port = htons(1900); to.sin_addr.s_addr = inet_addr("239.255.255.250");
    static const char *st[4] = { "urn:schemas-upnp-org:device:InternetGatewayDevice:1", "urn:schemas-upnp-org:service:WANIPConnection:1",
                                 "urn:schemas-upnp-org:service:WANPPPConnection:1", "urn:schemas-upnp-org:device:InternetGatewayDevice:2" };
    char locs[8][256];
    int nl = 0;
    for (int round = 0; round < 2 && !nl; round++) {
        for (int i = 0; i < 4; i++) {
            char m[512];
            int n = snprintf(m, sizeof m, "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: %s\r\n\r\n", st[i]);
            sendto(s, m, n, 0, (struct sockaddr *)&to, sizeof to);
        }
        double end = ee_now() + 2500.0;
        while (ee_now() < end && nl < 8) {
            fd_set fs;
            FD_ZERO(&fs); FD_SET(s, &fs);
            struct timeval tv = { 0, 200000 };
            if (select(0, &fs, NULL, NULL, &tv) <= 0) continue;
            char r[2048];
            int n = recv(s, r, sizeof r - 1, 0);
            if (n <= 0) continue;
            r[n] = 0;
            for (char *p = r; *p; ) {
                char *e = strstr(p, "\r\n");
                if (!e) break;
                *e = 0;
                if (!_strnicmp(p, "LOCATION:", 9)) {
                    char *v = p + 9;
                    while (*v == ' ') v++;
                    int dup = 0;
                    for (int k = 0; k < nl; k++) if (!strcmp(locs[k], v)) dup = 1;
                    if (!dup && strlen(v) < 256) strcpy(locs[nl++], v);
                }
                p = e + 2;
            }
        }
    }
    closesocket(s);
    for (int i = 0; i < nl; i++) {
        ee_log("network: router found at %s", locs[i]);
        if (try_description(locs[i], g)) return 1;
    }
    return 0;
}

static int soap(const char *action, const char *args, char *out, int outsz)
{
    static char body[4096];
    snprintf(body, sizeof body,
             "<?xml version=\"1.0\"?>\r\n<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
             "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:%s xmlns:u=\"%s\">%s</u:%s></s:Body></s:Envelope>\r\n",
             action, s_gw.service, args, action);
    char sa[256];
    snprintf(sa, sizeof sa, "%s#%s", s_gw.service, action);
    int code = http(&s_gw.ctrl, "POST", sa, body, out, outsz, NULL);
    if (code != 200) {
        char ec[16] = { 0 };
        xml_tag(out, "errorCode", ec, sizeof ec);
        return ec[0] ? -atoi(ec) : -(code ? code : 1);
    }
    return 1;
}

static int add_mapping(int port, const char *proto, int lease)
{
    char args[768], out[8192];
    snprintf(args, sizeof args,
             "<NewRemoteHost></NewRemoteHost><NewExternalPort>%d</NewExternalPort><NewProtocol>%s</NewProtocol>"
             "<NewInternalPort>%d</NewInternalPort><NewInternalClient>%s</NewInternalClient><NewEnabled>1</NewEnabled>"
             "<NewPortMappingDescription>Empire Earth Re-Vision</NewPortMappingDescription><NewLeaseDuration>%d</NewLeaseDuration>",
             port, proto, port, s_gw.local_ip, lease);
    return soap("AddPortMapping", args, out, sizeof out);
}
static void del_mapping(int port, const char *proto)
{
    char args[256], out[4096];
    snprintf(args, sizeof args, "<NewRemoteHost></NewRemoteHost><NewExternalPort>%d</NewExternalPort><NewProtocol>%s</NewProtocol>", port, proto);
    int r = soap("DeletePortMapping", args, out, sizeof out);
    ee_log("network: router port %s %d closed (%d)", proto, port, r);
}
static int private_ip(const char *ip)
{
    unsigned a, b, c, d;
    if (sscanf(ip, "%u.%u.%u.%u", &a, &b, &c, &d) != 4) return 1;
    return a == 10 || a == 127 || a == 0 || (a == 172 && b >= 16 && b < 32) || (a == 192 && b == 168) || (a == 100 && b >= 64 && b < 128) ||
           (a == 169 && b == 254);
}

#define MAXP 8
static int s_mapped_ports[MAXP], s_nmapped, s_lease = 3600, s_toasted, s_failed;
static double s_mapped_at;
static volatile LONG s_want_host;
static HANDLE s_wake;

/* the ports to forward: every port the game listens on, and the game's own 33334 / 33335 from the
   start (the game opens them only when the match starts, after the room) */
static int wanted_ports(int *ports)
{
    int n = hosting_ports(ports, MAXP - 2);
    static const int game[2] = { 33334, 33335 };
    for (int g = 0; g < 2; g++) {
        int have = 0;
        for (int i = 0; i < n; i++) if (ports[i] == game[g]) have = 1;
        if (!have) ports[n++] = game[g];
    }
    return n;
}

static void open_ports(void)
{
    int ports[MAXP], np = wanted_ports(ports), todo[MAXP], nt = 0;
    for (int i = 0; i < np; i++) {
        int have = 0;
        for (int j = 0; j < s_nmapped; j++) if (s_mapped_ports[j] == ports[i]) have = 1;
        if (!have) todo[nt++] = ports[i];
    }
    if (!nt || s_failed) return;
    if (!s_gw.ok && !discover(&s_gw)) {
        s_failed = 1;
        toast_show(L"Hosting: no router answered, so its port could not be opened automatically.",
                   L"Players on the internet may not reach you. Forward TCP and UDP 33334-33336 to this PC (see the README).", 16000);
        return;
    }
    ee_log("network: router control %s:%d%s (%s), this PC %s", s_gw.ctrl.host, s_gw.ctrl.port, s_gw.ctrl.path, s_gw.service, s_gw.local_ip);
    int ok = 0, fail = 0, err = 0;
    for (int i = 0; i < nt; i++) {
        static const char *pr[2] = { "TCP", "UDP" };
        int any = 0;
        for (int j = 0; j < 2; j++) {
            int r = add_mapping(todo[i], pr[j], s_lease);
            if (r == -725 && s_lease) { s_lease = 0; r = add_mapping(todo[i], pr[j], 0); }   /* only permanent leases */
            if (r > 0) { ok++; any = 1; } else { fail++; err = -r; }
            ee_log("network: router port %s %d -> %s: %s (%d)", pr[j], todo[i], s_gw.local_ip, r > 0 ? "open" : "refused", r);
        }
        if (any && s_nmapped < MAXP) s_mapped_ports[s_nmapped++] = todo[i];
    }
    s_mapped_at = ee_now();
    if (s_toasted && !fail) return;                  /* more ports later (the match started): no second notice */
    s_toasted = 1;
    char out[4096], ext[64] = { 0 };
    if (soap("GetExternalIPAddress", "", out, sizeof out) > 0) xml_tag(out, "NewExternalIPAddress", ext, sizeof ext);
    wchar_t l1[160], l2[160];
    if (!fail) {
        _snwprintf(l1, 160, L"Hosting: your router now forwards the game's ports to this PC.");
        if (ext[0] && private_ip(ext))
            _snwprintf(l2, 160, L"But the router is behind another router or your provider's network (CGNAT): internet players may not reach you.");
        else if (ext[0]) _snwprintf(l2, 160, L"Players can also join with Direct Connect: %S", ext);
        else l2[0] = 0;
    } else {
        s_failed = 1;
        _snwprintf(l1, 160, L"Hosting: the router refused to open the game's ports (UPnP error %d).", err);
        _snwprintf(l2, 160, L"Players on the internet may not reach you. Forward TCP and UDP 33334-33336 to %S (see the README).", s_gw.local_ip);
    }
    toast_show(l1, l2, 14000);
}
static void close_ports(void)
{
    for (int i = 0; i < s_nmapped; i++) { del_mapping(s_mapped_ports[i], "TCP"); del_mapping(s_mapped_ports[i], "UDP"); }
    s_nmapped = 0; s_toasted = 0; s_failed = 0; s_gw.ok = 0;
}

/* decides whether to forward the ports: after a moment of hosting (not for a quick look at the
   host screen), until a while after hosting ended. Runs on its own thread, twice a second, because
   the game's room screens do not redraw all the time. */
static DWORD WINAPI upnp_thread(void *arg)
{
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    int active = 0, last_role = 0, last_sig = 0;
    double host_since = 0, host_gone = 0;
    for (;;) {
        WaitForSingleObject(s_wake, 500);
        double now = ee_now();
        {   /* test: a file "ee2k_toast_test" next to the game shows a notice */
            char p[MAX_PATH];
            snprintf(p, sizeof p, "%s\\ee2k_toast_test", g_dir);
            if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) {
                DeleteFileA(p);
                toast_show(L"Hosting: your router now forwards the game's ports to this PC.", L"Players can also join with Direct Connect: 203.0.113.7", 30000);
            }
        }
        int role = net_role();
        if (role != last_role) {
            ee_log("network: %s", role == 1 ? "this PC hosts a game" : role == 2 ? "this PC plays in someone else's game" : "no network game");
            if (role == 1) host_since = now;
            if (last_role == 1) host_gone = now;
            last_role = role;
        }
        if (!cfg_auto_port) continue;
        int want = active;
        if (role == 1 && now - host_since > 1500.0) want = 1;
        if (role != 1 && now - host_gone > 8000.0) want = 0;
        s_want_host = want;
        int pp[MAXP], np = hosting_ports(pp, MAXP), sig = np;
        for (int i = 0; i < np; i++) sig = sig * 31 + pp[i];
        if (want && (!active || sig != last_sig)) { open_ports(); active = 1; last_sig = sig; }
        else if (!want && active) { close_ports(); active = 0; last_sig = 0; }
        if (want && s_nmapped && s_lease && now - s_mapped_at > 40 * 60 * 1000.0) {   /* renew the lease */
            for (int i = 0; i < s_nmapped; i++) { add_mapping(s_mapped_ports[i], "TCP", s_lease); add_mapping(s_mapped_ports[i], "UDP", s_lease); }
            s_mapped_at = ee_now();
            ee_log("network: router lease renewed");
        }
    }
    return 0;
}


/* ------------------------------------------------------------------ multiplayer: the game's data check */
/* When a player joins, the host compares a number made from the game's files (Empire Earth.exe at
   startup, 0x5382ca -> 0x919868): the byte sums of Low-Level Engine.dll, TCP Protocol.dll, every
   Data\Db\*.dat, the AI scripts and models, plus the archives' time stamps. A different number
   means "To join this game you need version ...". The last part of the version in the main menu
   is this number too. Re-Vision's menu and HUD files (Data\Db\dbui*.dat) only change the screen,
   never the game, but they are different for every HUD and screen size - so Re-Vision players
   with different sizes, or without Re-Vision, could not join each other. Their byte sums are
   taken out of the number again; rules files (dbtechtree.dat for the Engineer) still count, so
   players with different rules are still kept apart. GOG / Gold exe only (the code is checked). */
static DWORD byte_sum(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    static BYTE buf[65536];
    DWORD sum = 0;
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0)
        for (size_t i = 0; i < n; i++) sum += buf[i];
    fclose(f);
    return sum;
}
/* 3.9.3: 1 if file a is file b with only the keys of the buttons changed (dbButtons.dat: a count, then 224-byte
   records; the key is the last 4 bytes of each) */
static int hotkeys_only(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int ok = fa && fb, i = 0, c1, c2;
    long pos = 0;
    while (ok) {
        c1 = fgetc(fa); c2 = fgetc(fb);
        if (c1 == EOF || c2 == EOF) { ok = c1 == c2 && pos > 4; break; }
        if (c1 != c2 && (pos < 4 || (pos - 4) % 224 < 220)) ok = 0;
        pos++; (void)i;
    }
    if (fa) fclose(fa);
    if (fb) fclose(fb);
    return ok;
}
static DWORD cs_delta(int *nfiles, int *norig)            /* what Re-Vision's menu and HUD files add to the number */
{
    DWORD delta = 0;
    char pat[MAX_PATH], p[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    *nfiles = *norig = 0;
    snprintf(pat, sizeof pat, "%s\\Data\\Db\\dbui*.dat", g_dir);
    if ((h = FindFirstFileA(pat, &fd)) != INVALID_HANDLE_VALUE) {
        do {
            snprintf(p, sizeof p, "%s\\Data\\Db\\%s", g_dir, fd.cFileName);
            delta += byte_sum(p);
            ++*nfiles;
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    /* NeoEE brings its own dbuicontrols.dat (NeoEE players' number counts it): the installer keeps it in
       EE2K-backup, and the check counts it as NeoEE would without Re-Vision. (The GOG game has no such
       files of its own: anything kept there came from another mod and is not counted.) */
    {   /* 3.9.3: the launcher's hotkeys (Data\Db\dbButtons.dat): a copy of the game's own (or of the file another mod
           had put there) with only the unit commands' keys changed - checked byte by byte, then counted as before */
        char act[MAX_PATH], cur[MAX_PATH], base[MAX_PATH];
        snprintf(act, sizeof act, "%s\\EE2K\\hotkeys\\active.txt", g_dir);
        snprintf(cur, sizeof cur, "%s\\Data\\Db\\dbButtons.dat", g_dir);
        snprintf(base, sizeof base, "%s\\EE2K\\hotkeys\\dbbuttons.base.dat", g_dir);
        int base_loose = GetFileAttributesA(base) != INVALID_FILE_ATTRIBUTES;
        if (!base_loose) snprintf(base, sizeof base, "%s\\EE2K\\hotkeys\\dbbuttons.original.dat", g_dir);
        if (GetFileAttributesA(act) != INVALID_FILE_ATTRIBUTES && hotkeys_only(cur, base)) {
            delta += byte_sum(cur) - (base_loose ? byte_sum(base) : 0);
            ++*nfiles;
        }
    }
    snprintf(pat, sizeof pat, "%s\\EE2K-backup\\files\\Data\\db\\dbui*.dat", g_dir);
    if (strstr(ee_regkey(), "\\Neo\\") && (h = FindFirstFileA(pat, &fd)) != INVALID_HANDLE_VALUE) {
        do {
            snprintf(p, sizeof p, "%s\\EE2K-backup\\files\\Data\\db\\%s", g_dir, fd.cFileName);
            delta -= byte_sum(p);
            ++*norig;
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    return delta;
}
static int cs_build_ok(void)
{
    const BYTE *code = (const BYTE *)0x5382ca;
    BYTE *base = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    return nt->OptionalHeader.ImageBase == 0x400000 && nt->OptionalHeader.SizeOfImage >= 0x51a000 &&
           ((code[0] == 0xa3 && *(const DWORD *)(code + 1) == 0x919868) || code[0] == 0xe8);
}
/* 3.5: the number is put right where the game makes it (the plugin is loaded before that), so everything that
   reads it - the version text, NeoEE's dreXmod - sees the corrected number. The stub replaces the game's
   "mov [0x919868], eax" (5 bytes) with a call. */
DWORD rv_cs_delta __asm__("rv_cs_delta");
volatile LONG rv_cs_hits __asm__("rv_cs_hits");
__attribute__((naked)) static void cs_stub(void)
{
    __asm__ volatile("subl rv_cs_delta, %eax\n\t"
                     "movl %eax, 0x919868\n\t"
                     "lock incl rv_cs_hits\n\t"
                     "ret");
}
void net_early(void)
{
    static int done;
    if (done++ || !cs_build_ok() || *(const BYTE *)0x5382ca != 0xa3) return;
    int n, m;
    rv_cs_delta = cs_delta(&n, &m);
    if (!rv_cs_delta) return;
    BYTE *at = (BYTE *)0x5382ca;
    DWORD old;
    if (!VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old)) return;
    at[0] = 0xe8;
    *(DWORD *)(at + 1) = (DWORD)cs_stub - (DWORD)(at + 5);
    VirtualProtect(at, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 5);
    ee_log("multiplayer: %d menu and HUD files are left out of the data check%s (from the start)", n, m ? " (the game's own counted instead)" : "");
}
static void checksum_fix(void)
{
    static int state;
    static DWORD written, delta, last_check;
    if (state < 0) return;
    if (!state) {
        if (!cs_build_ok()) {
            state = -1;
            ee_log("multiplayer: data check left as it is (another game build)");
            return;
        }
        int n, m;
        delta = rv_cs_hits ? rv_cs_delta : cs_delta(&n, &m);
        state = 1;
        if (!rv_cs_hits) ee_log("multiplayer: %d menu and HUD files are left out of the data check%s", n, m ? " (the game's own counted instead)" : "");
    }
    DWORD v = *(volatile DWORD *)0x919868;
    if (!v || !delta) return;
    if (rv_cs_hits) written = v;                          /* put right already where the game made it */
    else if (v != written) {
        written = v - delta;
        *(volatile DWORD *)0x919868 = written;
    } else if (GetTickCount() - last_check < 1000) return; /* then every second: the text still right? */
    if (rv_cs_hits && GetTickCount() - last_check < 1000) return;
    last_check = GetTickCount();
    /* the version text ("v2.00." + the number's low 13 bits) goes with every join request and is the
       version in the main menu: made again from the corrected number. Anything after the number stays
       (NeoEE's dreXmod adds " (dreXmod 3.4)"). */
    typedef void *(__attribute__((thiscall)) *assign_fn)(void *, const char *);
    typedef const char *(__attribute__((thiscall)) *text_fn)(void *);
    HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
    assign_fn assign = lle ? (assign_fn)GetProcAddress(lle, "??4UWideString@@QAEAAV0@PBD@Z") : NULL;
    text_fn text = lle ? (text_fn)GetProcAddress(lle, "??BUWideString@@QBEPBDXZ") : NULL;
    char want[16], ver[96];
    snprintf(want, sizeof want, "v2.00.%04lu", (unsigned long)(written & 0x1fff));
    const char *cur = text ? text((void *)0x913260) : NULL;
    const char *rest = "";
    if (cur && !strncmp(cur, "v2.00.", 6)) {
        rest = cur + 6;
        while (*rest >= '0' && *rest <= '9') rest++;
        if (!strncmp(cur, want, strlen(want)) && rest - cur == (long)strlen(want)) return;   /* already right */
    }
    snprintf(ver, sizeof ver, "%s%.70s", want, rest);
    if (assign) assign((void *)0x913260, ver);
    ee_log("multiplayer: data check %lu, version %s (as without Re-Vision's menu and HUD files)", (unsigned long)written, ver);
}

/* ------------------------------------------------------------------ every frame */
void net_poll(void)
{
    checksum_fix();
    if (cfg_auto_port < 0) {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        cfg_auto_port = GetPrivateProfileIntA("Network", "AutoOpenPort", 1, ini);
        GetPrivateProfileStringA("Network", "UPnPGateway", "", cfg_gateway, sizeof cfg_gateway, ini);
    }
    hook_network();
    if (!s_wake && (s_hooked_exe || s_hooked_plugin)) {
        s_wake = CreateEventA(NULL, FALSE, FALSE, NULL);
        HANDLE t = CreateThread(NULL, 0, upnp_thread, NULL, 0, NULL);
        if (t) CloseHandle(t);
    }
}
