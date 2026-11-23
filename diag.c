/* Re-Vision 3.5.1: the freeze check.
   A game that stops answering at the main menu can be stuck in three ways: no new pictures (the
   game's loop stopped, or the pictures do not reach the screen), no input reaching the game (the
   mouse and keyboard are read but kept from it), or another window in front of it. A small thread
   looks at this every second for the first ten minutes of each start and writes what it sees into
   ee2k_renderer.log:
   - "check:" lines every 30 s (pictures, mouse / keyboard reads, clicks, which window is in front),
   - "freeze:" lines as soon as no new picture came for 4 s while the game's window is in front,
     with where the game's main thread is (module + offset, like the crash report).
   [Debug] FreezeCheck=0 turns it off. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "d3d11_backend.h"

extern char g_dir[MAX_PATH];
extern HWND g_panel_hwnd;
void ee_log(const char *fmt, ...);
double ee_now(void);

/* counters kept by panel.c (the input hooks) */
extern volatile LONG g_diag_mouse_reads, g_diag_key_reads, g_diag_clicks, g_diag_clicks_kept, g_diag_msg_clicks;
int panel_diag_state(int *panel_open, int *report_open, int *paused);

static DWORD s_main_tid;
static HANDLE s_main;
static volatile LONG s_started;

static void mod_off(DWORD a, char *out, size_t n)
{
    HMODULE m = NULL;
    char p[MAX_PATH] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)(UINT_PTR)a, &m) && m) {
        GetModuleFileNameA(m, p, sizeof p);
        const char *b = strrchr(p, '\\');
        snprintf(out, n, "%s+%lx", b ? b + 1 : p, (unsigned long)(a - (DWORD)(UINT_PTR)m));
    } else snprintf(out, n, "%08lx", (unsigned long)a);
}

static int readable(const void *p, size_t n)
{
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery(p, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    return (const BYTE *)p + n <= (const BYTE *)mi.BaseAddress + mi.RegionSize;
}

static int is_code(DWORD a)
{
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery((void *)(UINT_PTR)a, &mi, sizeof mi) || mi.State != MEM_COMMIT || mi.Type != MEM_IMAGE) return 0;
    return (mi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
}

/* where the main thread is: its instruction and the code addresses on its stack */
static void main_thread_where(void)
{
    if (!s_main) return;
    if (SuspendThread(s_main) == (DWORD)-1) return;
    CONTEXT c;
    memset(&c, 0, sizeof c);
    c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    int ok = GetThreadContext(s_main, &c);
    DWORD stack[96];
    int ns = 0;
    if (ok && readable((void *)(UINT_PTR)c.Esp, 4))
        for (; ns < 96 && readable((void *)(UINT_PTR)(c.Esp + ns * 4), 4); ns++) stack[ns] = ((DWORD *)(UINT_PTR)c.Esp)[ns];
    ResumeThread(s_main);
    if (!ok) { ee_log("freeze:   main thread: its state could not be read"); return; }
    char w[160];
    mod_off(c.Eip, w, sizeof w);
    ee_log("freeze:   main thread at %s", w);
    int shown = 0;
    for (int i = 0; i < ns && shown < 14; i++)
        if (is_code(stack[i])) {
            mod_off(stack[i], w, sizeof w);
            ee_log("freeze:   stack +%03x: %s", i * 4, w);
            shown++;
        }
}

static void front_window(char *out, size_t n, int *ours)
{
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    *ours = 0;
    if (!fg) { snprintf(out, n, "none"); return; }
    GetWindowThreadProcessId(fg, &pid);
    if (pid == GetCurrentProcessId()) {
        *ours = 1;
        char cls[64] = "";
        GetClassNameA(fg, cls, sizeof cls);
        snprintf(out, n, "the game (%s%s)", fg == g_panel_hwnd ? "its main window" : "window class ", fg == g_panel_hwnd ? "" : cls);
        return;
    }
    char p[MAX_PATH] = "?";
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (h) {
        DWORD k = sizeof p;
        if (!QueryFullProcessImageNameA(h, 0, p, &k)) strcpy(p, "?");
        CloseHandle(h);
    }
    const char *b = strrchr(p, '\\');
    snprintf(out, n, "another program: %s", b ? b + 1 : p);
}

static void proc_name(DWORD pid, char *out, size_t n)
{
    char p[MAX_PATH] = "?";
    if (pid == GetCurrentProcessId()) { snprintf(out, n, "the game"); return; }
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (h) {
        DWORD k = sizeof p;
        if (!QueryFullProcessImageNameA(h, 0, p, &k)) strcpy(p, "?");
        CloseHandle(h);
    }
    const char *b = strrchr(p, '\\');
    snprintf(out, n, "%s", b ? b + 1 : p);
}

/* the visible windows above the game's window that overlap it (class, program, place, style) */
void diag_windows_above(HWND game)
{
    RECT g;
    if (!game || !GetWindowRect(game, &g)) return;
    int n = 0;
    for (HWND w = GetWindow(game, GW_HWNDPREV); w && n < 12; w = GetWindow(w, GW_HWNDPREV)) {
        RECT r, x;
        if (!IsWindowVisible(w) || IsIconic(w) || !GetWindowRect(w, &r) || !IntersectRect(&x, &r, &g)) continue;
        char cls[64] = "", prog[MAX_PATH];
        DWORD pid = 0;
        GetClassNameA(w, cls, sizeof cls);
        GetWindowThreadProcessId(w, &pid);
        proc_name(pid, prog, sizeof prog);
        ee_log("  over the game: %s, window class %s, %ldx%ld at %ld,%ld, style %08lx/%08lx", prog, cls,
               r.right - r.left, r.bottom - r.top, r.left, r.top,
               (unsigned long)GetWindowLongA(w, GWL_STYLE), (unsigned long)GetWindowLongA(w, GWL_EXSTYLE));
        n++;
    }
    if (!n) ee_log("  over the game: no other window");
}

extern volatile LONG g_occluded_presents;
static DWORD WINAPI diag_thread(void *arg)
{
    double t0 = ee_now(), last_line = 0, stall_from = 0;
    DWORD last_frames = G.frames, f_line = G.frames;
    LONG m0 = g_diag_mouse_reads, k0 = g_diag_key_reads, c0 = g_diag_clicks, ck0 = g_diag_clicks_kept, mc0 = g_diag_msg_clicks;
    int stalls = 0, logged_stall = 0, last_ours = -1;
    double frame_t = ee_now();
    ee_log("freeze check: on for 10 minutes (pictures, input and the window in front, see [Debug] FreezeCheck)");
    while (ee_now() - t0 < 600000.0) {
        Sleep(1000);
        double now = ee_now();
        DWORD f = G.frames;
        if (f != last_frames) { last_frames = f; frame_t = now; if (logged_stall) { ee_log("freeze: pictures again after %.0f s", (now - stall_from) / 1000.0); logged_stall = 0; } }
        char front[200];
        int ours;
        front_window(front, sizeof front, &ours);
        if (ours != last_ours) {
            if (last_ours >= 0) ee_log("check: window in front now %s", front);
            last_ours = ours;
        }
        /* no new picture for 4 s while the game is in front */
        if (ours && now - frame_t > 4000.0 && !logged_stall && stalls < 5) {
            stalls++;
            logged_stall = 1;
            stall_from = frame_t;
            int po, ro, pa;
            panel_diag_state(&po, &ro, &pa);
            ee_log("freeze: no new picture for %.0f s (pictures so far %lu, settings panel %d, match report %d, input pause %d)",
                   (now - frame_t) / 1000.0, (unsigned long)f, po, ro, pa);
            main_thread_where();
            diag_windows_above(g_panel_hwnd);
            { extern void ee_session_note(const char *); ee_session_note("no pictures"); }
        }
        if (now - last_line >= 30000.0) {
            int po, ro, pa;
            panel_diag_state(&po, &ro, &pa);
            static LONG occ0;
            LONG occ = g_occluded_presents;
            if (occ != occ0) { ee_log("check: %ld pictures not shown by Windows (occluded)", (long)(occ - occ0)); occ0 = occ; }
            LONG m = g_diag_mouse_reads, k = g_diag_key_reads, c = g_diag_clicks, ck = g_diag_clicks_kept, mc = g_diag_msg_clicks;
            ee_log("check: %lu new pictures, mouse read %ld times, keyboard %ld, clicks %ld (kept from the game %ld, as messages %ld), "
                   "settings panel %d, match report %d, input pause %d, in front: %s",
                   (unsigned long)(f - f_line), (long)(m - m0), (long)(k - k0), (long)(c - c0), (long)(ck - ck0), (long)(mc - mc0),
                   po, ro, pa, front);
            f_line = f; m0 = m; k0 = k; c0 = c; ck0 = ck; mc0 = mc;
            last_line = now;
        }
    }
    ee_log("freeze check: done (10 minutes)");
    return 0;
}

/* from the game's main thread (backend_present), once */
void diag_start(void)
{
    if (InterlockedExchange(&s_started, 1)) return;
    char ini[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Debug", "FreezeCheck", 1, ini)) return;
    s_main_tid = GetCurrentThreadId();
    s_main = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, s_main_tid);
    HANDLE t = CreateThread(NULL, 0, diag_thread, NULL, 0, NULL);
    if (t) CloseHandle(t);
}
