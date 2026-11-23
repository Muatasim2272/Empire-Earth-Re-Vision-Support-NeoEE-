/* ------------------------------------------------------------------ 3.6: the problem report */
/* "Report a problem" (top right) writes one text file to the Desktop that can be attached to a message:
   what the PC and the game are, the settings, how the last game ended and the end of the logs
   (ee2k_renderer.log; NeoEE: dreXmod's log). The Windows user name and the PC's name are replaced by
   <user> and <pc>. Nothing is sent anywhere: the file is only saved and shown in File Explorer.
   The game writes EE2K-backup\session.txt when it starts and removes it when it closes normally, so a
   file left over means the last game crashed or was ended in Task Manager: the link then shows in gold. */
static char g_last_session[512];

static void last_session_check(void)
{
    wchar_t p[MAX_PATH];
    path(p, L"EE2K-backup\\session.txt");
    FILE *f = _wfopen(p, L"rb");
    if (!f) return;
    size_t n = fread(g_last_session, 1, sizeof g_last_session - 1, f);
    fclose(f);
    g_last_session[n] = 0;
    DWORD pid = 0;
    sscanf(g_last_session, "running %lu", &pid);
    if (pid && pid == g_game_pid) return;                       /* the game that opened us */
    HANDLE h = pid ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : NULL;
    if (h) {
        DWORD code = 0;
        int alive = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
        CloseHandle(h);
        if (alive) return;                                       /* still running */
    }
    g_last_bad = 1;
    _snwprintf(g_status, 256, L"%s - \"Report a problem\" (top right) makes a report to send.",
               strstr(g_last_session, "crashed") ? L"The last game crashed" : strstr(g_last_session, "no pictures") ?
               L"The last game stopped drawing" : L"The last game did not close normally");
}

typedef struct { char *p; size_t n, cap; } Buf;
static void bput(Buf *b, const char *s, size_t n)
{
    if (b->n + n + 1 > b->cap) {
        size_t c = (b->cap + n + 1) * 2;
        char *q = realloc(b->p, c);
        if (!q) return;
        b->p = q; b->cap = c;
    }
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}
static void bprintf(Buf *b, const char *fmt, ...)
{
    char t[2048];
    va_list a;
    va_start(a, fmt);
    int n = vsnprintf(t, sizeof t, fmt, a);
    va_end(a);
    if (n > 0) bput(b, t, (size_t)n < sizeof t ? (size_t)n : sizeof t - 1);
}
static void utf8(const wchar_t *w, char *o, int n) { WideCharToMultiByte(CP_UTF8, 0, w, -1, o, n, NULL, NULL); }

/* the last lines of a text file (lines of 1 KB at most); "only" keeps the lines containing it */
static void put_tail(Buf *b, const wchar_t *file, int lines, const char *only)
{
    FILE *f = _wfopen(file, L"rb");
    if (!f) { bprintf(b, "(not found)\r\n"); return; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    long from = size > 600000 ? size - 600000 : 0;
    fseek(f, from, SEEK_SET);
    char *t = malloc((size_t)(size - from) + 1);
    if (!t) { fclose(f); return; }
    size_t n = fread(t, 1, (size_t)(size - from), f);
    fclose(f);
    t[n] = 0;
    for (size_t i = 0; i < n; i++) if (!t[i]) t[i] = ' ';
    size_t *st = malloc(sizeof(size_t) * (size_t)lines), *ln = malloc(sizeof(size_t) * (size_t)lines);
    int k = 0;                                   /* a ring of the last matching lines */
    long total = 0;
    for (size_t i = 0; i < n && st && ln;) {
        size_t e = i;
        while (e < n && t[e] != '\n') e++;
        size_t len = e - i;
        while (len && t[i + len - 1] == '\r') len--;
        int keep = 1;
        if (only) { char c = t[i + len]; t[i + len] = 0; keep = strstr(t + i, only) != NULL; t[i + len] = c; }
        if (keep) { st[k] = i; ln[k] = len; k = (k + 1) % lines; total++; }
        i = e + 1;
    }
    if (!total) bprintf(b, "(nothing)\r\n");
    int cnt = total < lines ? (int)total : lines, first = total < lines ? 0 : k;
    for (int q = 0; q < cnt && st && ln; q++) {
        int r = (first + q) % lines;
        bput(b, t + st[r], ln[r] > 1024 ? 1024 : ln[r]);
        bput(b, "\r\n", 2);
    }
    free(st); free(ln); free(t);
}

/* the user's and the PC's names out of the text (any letter case) */
static void scrub(Buf *b, const char *word, const char *with)
{
    size_t wl = strlen(word), hl = strlen(with);
    if (wl < 3 || !b->p) return;
    Buf o = { 0 };
    for (size_t i = 0; i < b->n;) {
        if (i + wl <= b->n && !_strnicmp(b->p + i, word, wl)) { bput(&o, with, hl); i += wl; }
        else { bput(&o, b->p + i, 1); i++; }
    }
    free(b->p);
    *b = o;
}

static void make_report(HWND h)
{
    Buf b = { 0 };
    char t[1024];
    SYSTEMTIME st;
    GetLocalTime(&st);
    bprintf(&b, "Empire Earth Re-Vision - problem report\r\n");
    bprintf(&b, "Made %04d-%02d-%02d %02d:%02d by the Re-Vision launcher (%s). Names on this PC are replaced by <user> and <pc>.\r\n\r\n",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, "3.10.0");
    /* the PC */
    typedef LONG (WINAPI *rtl_fn)(OSVERSIONINFOW *);
    rtl_fn rtl = (rtl_fn)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
    OSVERSIONINFOW v;
    memset(&v, 0, sizeof v);
    v.dwOSVersionInfoSize = sizeof v;
    if (rtl) rtl(&v);
    bprintf(&b, "== PC\r\nWindows %lu.%lu build %lu\r\n", v.dwMajorVersion, v.dwMinorVersion, v.dwBuildNumber);
    bprintf(&b, "Monitor %d x %d, %d Hz, launcher scale %.2f\r\n", g_mon_w, g_mon_h, g_refresh, g_scale);
    utf8(g_dir, t, sizeof t);
    bprintf(&b, "Game folder: %s\r\nGame: %s\r\n", t, game_is_neoee() ? "NeoEE's copy (online play)" : "GOG / Gold");
    wchar_t p[MAX_PATH];
    path(p, L"EE2K-backup\\screen.txt");
    FILE *f = _wfopen(p, L"rb");
    if (f) { size_t n = fread(t, 1, 60, f); fclose(f); t[n] = 0; for (size_t i = 0; i < n; i++) if (t[i] == '\r' || t[i] == '\n') t[i] = ' '; bprintf(&b, "Menus and HUD made for: %s\r\n", t); }
    /* the last game */
    bprintf(&b, "\r\n== The last game\r\n%s\r\n", g_last_bad ? g_last_session : "closed normally (or still running)\r\n");
    /* what stands out in the log */
    path(p, L"ee2k_renderer.log");
    bprintf(&b, "== Problems in ee2k_renderer.log\r\n");
    Buf x = { 0 };
    put_tail(&x, p, 40, "CRASH");
    if (x.p && strncmp(x.p, "(nothing)", 9)) bput(&b, x.p, x.n);
    free(x.p); memset(&x, 0, sizeof x);
    put_tail(&x, p, 30, "freeze:");
    if (x.p && strncmp(x.p, "(nothing)", 9)) bput(&b, x.p, x.n);
    free(x.p); memset(&x, 0, sizeof x);
    put_tail(&x, p, 20, "failed");
    if (x.p && strncmp(x.p, "(nothing)", 9)) bput(&b, x.p, x.n);
    free(x.p);
    /* the settings */
    bprintf(&b, "\r\n== Settings (ee2k_renderer.ini, without the comments)\r\n");
    f = _wfopen(g_ini, L"rb");
    if (f) {
        while (fgets(t, sizeof t, f)) {
            size_t n = strlen(t);
            while (n && (t[n - 1] == '\n' || t[n - 1] == '\r')) t[--n] = 0;
            if (!n || t[0] == ';') continue;
            bprintf(&b, "%s\r\n", t);
        }
        fclose(f);
    }
    bprintf(&b, "\r\n== ee2k_renderer.log (the last 500 lines)\r\n");
    put_tail(&b, p, 500, NULL);
    if (game_is_neoee()) {
        path(p, L"Data\\dxm\\logs\\drexmod.txt");
        bprintf(&b, "\r\n== NeoEE: dreXmod's log (the last 120 lines)\r\n");
        put_tail(&b, p, 120, NULL);
    }
    /* names out */
    wchar_t wn[256];
    DWORD n = 256;
    if (GetEnvironmentVariableW(L"USERNAME", wn, 256)) { utf8(wn, t, sizeof t); scrub(&b, t, "<user>"); WideCharToMultiByte(CP_ACP, 0, wn, -1, t, sizeof t, NULL, NULL); scrub(&b, t, "<user>"); }
    n = 256;
    if (GetComputerNameW(wn, &n)) { utf8(wn, t, sizeof t); scrub(&b, t, "<pc>"); }
    /* to the Desktop */
    wchar_t desk[MAX_PATH], out[MAX_PATH];
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, desk))) wcscpy(desk, g_dir);
    _snwprintf(out, MAX_PATH, L"%s\\Re-Vision problem report %04d-%02d-%02d %02d-%02d.txt", desk, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    f = _wfopen(out, L"wb");
    if (!f) {
        _snwprintf(g_status, 256, L"Could not save the report on the Desktop.");
        free(b.p);
        InvalidateRect(h, NULL, FALSE);
        return;
    }
    fwrite("\xef\xbb\xbf", 1, 3, f);
    if (b.p) fwrite(b.p, 1, b.n, f);
    fclose(f);
    free(b.p);
    /* the notice is done with */
    if (g_last_bad) {
        wchar_t s[MAX_PATH], r[MAX_PATH];
        path(s, L"EE2K-backup\\session.txt");
        path(r, L"EE2K-backup\\session-reported.txt");
        MoveFileExW(s, r, MOVEFILE_REPLACE_EXISTING);
        g_last_bad = 0;
    }
    wchar_t arg[MAX_PATH + 16];
    _snwprintf(arg, MAX_PATH + 16, L"/select,\"%s\"", out);
    ShellExecuteW(h, L"open", L"explorer.exe", arg, NULL, SW_SHOWNORMAL);
    _snwprintf(g_status, 256, L"Report saved on your Desktop - attach it to your message. It has no names from this PC.");
    InvalidateRect(h, NULL, FALSE);
}
