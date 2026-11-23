/* update.inc - Re-Vision 3.9: the launcher looks for a newer Re-Vision on GitHub.
 *
 * At every start (in the background) the launcher asks GitHub for the latest release of the repository
 * named in ee2k_renderer.ini, [Update] Repo=owner/name. If its version (the release's tag, "v4.0" or
 * "4.0") is newer than this one, the status line says so in gold; a click downloads the release's
 * "Re-Vision Setup.exe" into the temporary folder, starts it and closes the launcher (Setup replaces the
 * launcher, finds every copy of the game again and starts the launcher when it is done).
 * Empty Repo, or [Update] Check=0: no check. Nothing is sent but the request for the release.
 */
#include <winhttp.h>

#define RV_VERSION L"3.10.0"
#define WM_RV_UPDATE (WM_APP + 7)

static volatile LONG g_update;            /* 0 nothing, 1 a newer version, 2 downloading, 3 failed */
static wchar_t g_upd_tag[32], g_upd_url[1024];
static volatile LONG g_upd_pct = -1;

/* one HTTPS GET (follows GitHub's redirects to its download host); into *out (malloc), or to a file */
static int https_get(const wchar_t *url, char **out, DWORD *outn, HANDLE file)
{
    int ok = 0;
    URL_COMPONENTS uc;
    wchar_t host[256], upath[2048];
    memset(&uc, 0, sizeof uc);
    uc.dwStructSize = sizeof uc;
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = upath; uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(url, 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) return 0;
    HINTERNET s = WinHttpOpen(L"Empire-Earth-Re-Vision-Launcher/" RV_VERSION, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0);
    if (!s) s = WinHttpOpen(L"Empire-Earth-Re-Vision-Launcher/" RV_VERSION, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0);
    if (!s) return 0;
    WinHttpSetTimeouts(s, 8000, 8000, 15000, 30000);
    HINTERNET c = WinHttpConnect(s, host, uc.nPort, 0);
    HINTERNET r = NULL;
    if (c) r = WinHttpOpenRequest(c, L"GET", upath, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (r && WinHttpSendRequest(r, L"Accept: application/vnd.github+json, application/octet-stream\r\n", (DWORD)-1, NULL, 0, 0, 0) &&
        WinHttpReceiveResponse(r, NULL)) {
        DWORD code = 0, sz = sizeof code, total = 0, len = 0, lsz = sizeof len;
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &code, &sz, NULL);
        WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, NULL, &len, &lsz, NULL);
        if (code == 200) {
            char *buf = NULL;
            DWORD cap = 0, avail;
            ok = 1;
            while (WinHttpQueryDataAvailable(r, &avail) && avail) {
                char tmp[65536];
                DWORD got = 0;
                if (avail > sizeof tmp) avail = sizeof tmp;
                if (!WinHttpReadData(r, tmp, avail, &got) || !got) { ok = 0; break; }
                if (file) {
                    DWORD w = 0;
                    if (!WriteFile(file, tmp, got, &w, NULL) || w != got) { ok = 0; break; }
                    if (len) InterlockedExchange(&g_upd_pct, (LONG)((total + got) * 100.0 / len));
                } else {
                    if (total + got + 1 > cap) {
                        cap = (total + got + 1) * 2;
                        if (cap > (8u << 20)) { ok = 0; break; }
                        char *nb = realloc(buf, cap);
                        if (!nb) { ok = 0; break; }
                        buf = nb;
                    }
                    memcpy(buf + total, tmp, got);
                }
                total += got;
            }
            if (!file) {
                if (ok && buf) { buf[total] = 0; *out = buf; *outn = total; } else { free(buf); ok = 0; }
            } else if (len && total != len) ok = 0;
        }
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return ok;
}

/* where https://github.com/<repo>/releases/latest points (no redirects followed): its Location header.
   GitHub's web pages have no hourly limit per address, unlike its API */
static int https_location(const wchar_t *url, wchar_t *loc, DWORD n)
{
    int ok = 0;
    URL_COMPONENTS uc;
    wchar_t host[256], upath[2048];
    memset(&uc, 0, sizeof uc);
    uc.dwStructSize = sizeof uc;
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = upath; uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(url, 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) return 0;
    HINTERNET s = WinHttpOpen(L"Empire-Earth-Re-Vision-Launcher/" RV_VERSION, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0);
    if (!s) s = WinHttpOpen(L"Empire-Earth-Re-Vision-Launcher/" RV_VERSION, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0);
    if (!s) return 0;
    WinHttpSetTimeouts(s, 8000, 8000, 15000, 15000);
    HINTERNET c = WinHttpConnect(s, host, uc.nPort, 0), r = NULL;
    if (c) r = WinHttpOpenRequest(c, L"HEAD", upath, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    DWORD off = WINHTTP_DISABLE_REDIRECTS;
    if (r) WinHttpSetOption(r, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof off);
    if (r && WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, NULL, 0, 0, 0) && WinHttpReceiveResponse(r, NULL)) {
        DWORD code = 0, sz = sizeof code, ln = n * sizeof(wchar_t);
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &code, &sz, NULL);
        ok = code >= 300 && code < 400 && WinHttpQueryHeaders(r, WINHTTP_QUERY_LOCATION, NULL, loc, &ln, NULL);
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return ok;
}

/* "v4.0.1" -> 4, 0, 1; 1 if a is newer than b */
static int newer(const wchar_t *a, const wchar_t *b)
{
    while (*a && !iswdigit(*a)) a++;
    while (*b && !iswdigit(*b)) b++;
    for (int i = 0; i < 4; i++) {
        long x = wcstol(a, (wchar_t **)&a, 10), y = wcstol(b, (wchar_t **)&b, 10);
        if (x != y) return x > y;
        if (*a == L'.') a++;
        if (*b == L'.') b++;
        if (!iswdigit(*a) && !iswdigit(*b)) return 0;
    }
    return 0;
}

/* the value of "key":"..." after p (no escapes in the parts used) */
static const char *json_str(const char *p, const char *key, char *out, int n)
{
    char k[64];
    snprintf(k, sizeof k, "\"%s\"", key);
    const char *q = strstr(p, k);
    if (!q) return NULL;
    q += strlen(k);
    while (*q == ' ' || *q == ':') q++;
    if (*q != '"') return NULL;
    q++;
    int i = 0;
    while (*q && *q != '"' && i < n - 1) out[i++] = *q++;
    out[i] = 0;
    return q;
}

static DWORD WINAPI update_thread(void *arg)
{
    wchar_t repo[128], url[256];
    ini_str(L"Update", L"Repo", L"", repo, 128);
    char *body = NULL;
    DWORD n = 0;
    _snwprintf(url, 256, L"https://api.github.com/repos/%s/releases/latest", repo);
    char tag[64] = "", dl[1024] = "";
    if (https_get(url, &body, &n, NULL)) {      /* the release's own list of files */
        json_str(body, "tag_name", tag, sizeof tag);
        for (const char *p = body; (p = json_str(p, "browser_download_url", dl, sizeof dl)); ) {
            size_t l = strlen(dl);
            char low[1024];
            for (size_t i = 0; i <= l; i++) low[i] = (char)tolower((unsigned char)dl[i]);
            if (l > 4 && !strcmp(low + l - 4, ".exe") && strstr(low, "setup")) break;
            dl[0] = 0;
        }
        free(body);
        if (!tag[0] || !dl[0] || strncmp(dl, "https://", 8)) return 0;
        MultiByteToWideChar(CP_UTF8, 0, tag, -1, g_upd_tag, 32);
        MultiByteToWideChar(CP_UTF8, 0, dl, -1, g_upd_url, 1024);
    } else {                                    /* GitHub's hourly API limit: the release page's address names the tag */
        wchar_t loc[1024], asset[128];
        _snwprintf(url, 256, L"https://github.com/%s/releases/latest", repo);
        if (!https_location(url, loc, 1024)) return 0;
        const wchar_t *t = wcsstr(loc, L"/releases/tag/");
        if (!t) return 0;
        wcsncpy(g_upd_tag, t + 14, 31); g_upd_tag[31] = 0;
        ini_str(L"Update", L"Asset", L"Re-Vision.Setup.exe", asset, 128);   /* GitHub writes the spaces of a file's name as dots */
        _snwprintf(g_upd_url, 1024, L"https://github.com/%s/releases/download/%s/%s", repo, g_upd_tag, asset);
        _snwprintf(url, 256, L"https://github.com/%s/releases/expanded_assets/%s", repo, g_upd_tag);
        if (https_get(url, &body, &n, NULL)) {  /* the release's list of files, as GitHub's page shows it */
            for (char *p = body; (p = strstr(p, "/releases/download/")); p++) {
                char *e = strchr(p, '"');
                if (!e || e - p > 600) continue;
                char low[640];
                int l = (int)(e - p);
                for (int i = 0; i < l; i++) low[i] = (char)tolower((unsigned char)p[i]);
                low[l] = 0;
                if (l > 4 && !strcmp(low + l - 4, ".exe") && strstr(low, "setup")) {
                    char *h = p;
                    while (h > body && h[-1] != '"') h--;           /* the whole href: /owner/name/releases/download/... */
                    char full[1024];
                    snprintf(full, sizeof full, "https://github.com%.*s", (int)(e - h), h);
                    if (h[0] == '/') MultiByteToWideChar(CP_UTF8, 0, full, -1, g_upd_url, 1024);
                    break;
                }
            }
            free(body);
        }
    }
    if (!newer(g_upd_tag, RV_VERSION)) return 0;
    InterlockedExchange(&g_update, 1);          /* the window may not be there yet: it looks too once it is */
    MemoryBarrier();
    if (g_wnd) PostMessageW(g_wnd, WM_RV_UPDATE, 0, 0);
    return 0;
}

static int g_update_click(void) { return !g_repair && (g_update == 1 || g_update == 3); }

static void update_check(void)
{
    wchar_t repo[128];
    ini_str(L"Update", L"Repo", L"", repo, 128);
    if (!repo[0] || !wcschr(repo, L'/') || !ini_int(L"Update", L"Check", 1) || g_from_game) return;
    HANDLE t = CreateThread(NULL, 0, update_thread, NULL, 0, NULL);
    if (t) CloseHandle(t);
}

static wchar_t g_upd_file[MAX_PATH];
static DWORD WINAPI download_thread(void *arg)
{
    wchar_t tmp[MAX_PATH], tag[32];
    GetTempPathW(MAX_PATH, tmp);
    wcscpy(tag, g_upd_tag);
    for (wchar_t *c = tag; *c; c++) if (!iswalnum(*c) && *c != L'.') *c = L'_';
    _snwprintf(g_upd_file, MAX_PATH, L"%sRe-Vision Setup %s.exe", tmp, tag);
    HANDLE f = CreateFileW(g_upd_file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    int ok = f != INVALID_HANDLE_VALUE && https_get(g_upd_url, NULL, NULL, f);
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (ok) {                                   /* a Windows program, and not a tiny error page */
        HANDLE r = CreateFileW(g_upd_file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        char mz[2] = { 0, 0 };
        DWORD got = 0;
        LARGE_INTEGER size = { 0 };
        if (r != INVALID_HANDLE_VALUE) { ReadFile(r, mz, 2, &got, NULL); GetFileSizeEx(r, &size); CloseHandle(r); }
        ok = got == 2 && mz[0] == 'M' && mz[1] == 'Z' && size.QuadPart > (1 << 20);
    }
    if (!ok) DeleteFileW(g_upd_file);
    InterlockedExchange(&g_update, ok ? 4 : 3);
    PostMessageW(g_wnd, WM_RV_UPDATE, 0, 0);
    return 0;
}

static void update_status(void)
{
    if (g_repair) return;                       /* a repair comes first */
    const wchar_t *v = g_upd_tag[0] == L'v' || g_upd_tag[0] == L'V' ? g_upd_tag + 1 : g_upd_tag;
    if (g_update == 1) _snwprintf(g_status, 256, L"Re-Vision %s is out: click here to update", v);
    else if (g_update == 2) {
        LONG p = g_upd_pct;
        if (p >= 0) _snwprintf(g_status, 256, L"Downloading Re-Vision %s...  %ld%%", v, (long)p);
        else _snwprintf(g_status, 256, L"Downloading Re-Vision %s...", v);
    } else if (g_update == 3) _snwprintf(g_status, 256, L"The download did not work: click here to try again");
}

static void update_now(HWND h)
{
    if (g_update != 1 && g_update != 3) return;
    InterlockedExchange(&g_update, 2);
    InterlockedExchange(&g_upd_pct, -1);
    update_status();
    SetTimer(h, 77, 300, NULL);
    HANDLE t = CreateThread(NULL, 0, download_thread, NULL, 0, NULL);
    if (t) CloseHandle(t); else { InterlockedExchange(&g_update, 3); update_status(); }
    InvalidateRect(h, NULL, FALSE);
}

/* the window's message: the check found a version, or the download ended */
static void update_message(HWND h)
{
    if (g_update == 4) {                        /* start Setup and make way for it */
        KillTimer(h, 77);
        HINSTANCE r = ShellExecuteW(h, L"open", g_upd_file, NULL, NULL, SW_SHOWNORMAL);
        if ((INT_PTR)r > 32) { DestroyWindow(h); return; }
        InterlockedExchange(&g_update, 3);
    }
    if (g_update == 3) KillTimer(h, 77);
    update_status();
    InvalidateRect(h, NULL, FALSE);
}
