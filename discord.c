/* Re-Vision 3.9.7 (#30): Discord status for the GOG game.
   "Playing Empire Earth Re-Vision" with the age and the kind of game, e.g.
       Bronze Age
       Single player - 4 players            (elapsed time of the match)
   Discord's local IPC pipe (\\.\pipe\discord-ipc-N): a handshake with the Discord application's id, then
   SET_ACTIVITY whenever the text changes. Nothing is sent anywhere else, and nothing happens when Discord is
   not running (tried again every 30 s). NeoEE's copy has NeoEE's own Discord status, so it stays off there.
   ee2k_renderer.ini [Discord]: Status=0 turns it off; ClientId = the Discord application's id; OnNeoEE=1 also
   on NeoEE's copy. */
#include "d3d11_backend.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

int mi_in_match(void);
double mi_match_seconds(void);
int graphs_player_count(void);
void techtree_age_name(int e, wchar_t *out, int n);

static HANDLE s_pipe = INVALID_HANDLE_VALUE;
static char s_id[32];

static int send_frame(int op, const char *json)
{
    int n = (int)strlen(json);
    char *b = malloc((size_t)n + 8);
    if (!b) return 0;
    memcpy(b, &op, 4); memcpy(b + 4, &n, 4); memcpy(b + 8, json, (size_t)n);
    DWORD w = 0;
    BOOL ok = WriteFile(s_pipe, b, (DWORD)n + 8, &w, NULL) && w == (DWORD)n + 8;
    free(b);
    return ok;
}
static void drain(void)                     /* Discord's answers: read and dropped, so the pipe never fills */
{
    char buf[2048];
    DWORD avail = 0, got = 0;
    while (PeekNamedPipe(s_pipe, NULL, 0, NULL, &avail, NULL) && avail > 0)
        if (!ReadFile(s_pipe, buf, avail < sizeof buf ? avail : sizeof buf, &got, NULL) || !got) break;
}
static void disconnect(void)
{
    if (s_pipe != INVALID_HANDLE_VALUE) CloseHandle(s_pipe);
    s_pipe = INVALID_HANDLE_VALUE;
}
static int connect_discord(void)
{
    for (int i = 0; i < 10 && s_pipe == INVALID_HANDLE_VALUE; i++) {
        wchar_t p[64];
        _snwprintf(p, 64, L"\\\\.\\pipe\\discord-ipc-%d", i);
        s_pipe = CreateFileW(p, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    }
    if (s_pipe == INVALID_HANDLE_VALUE) return 0;
    char hs[96];
    snprintf(hs, sizeof hs, "{\"v\":1,\"client_id\":\"%s\"}", s_id);
    if (!send_frame(0, hs)) { disconnect(); return 0; }
    for (int t = 0; t < 50; t++) {                        /* its READY answer (up to 5 s) */
        DWORD avail = 0;
        if (!PeekNamedPipe(s_pipe, NULL, 0, NULL, &avail, NULL)) { disconnect(); return 0; }
        if (avail) break;
        Sleep(100);
    }
    drain();
    ee_log("discord: connected");
    return 1;
}
static void json_utf8(const wchar_t *w, char *out, int n)  /* UTF-8 with JSON escapes */
{
    char u[256];
    int k = WideCharToMultiByte(CP_UTF8, 0, w, -1, u, sizeof u, NULL, NULL);
    if (k <= 0) u[0] = 0;
    int j = 0;
    for (int i = 0; u[i] && j < n - 3; i++) {
        unsigned char c = (unsigned char)u[i];
        if (c == '"' || c == '\\') { out[j++] = '\\'; out[j++] = (char)c; }
        else if (c >= 32) out[j++] = (char)c;
    }
    out[j] = 0;
}

static DWORD WINAPI discord_thread(LPVOID p)
{
    (void)p;
    char last[1024] = "";
    long long start = 0;
    int was_in = -1;
    double next_try = 0;
    for (;;) {
        Sleep(s_pipe == INVALID_HANDLE_VALUE ? 2000 : 5000);
        if (s_pipe == INVALID_HANDLE_VALUE) {
            double now = (double)GetTickCount64();
            if (now < next_try) continue;
            next_try = now + 30000.0;
            if (!connect_discord()) continue;
            last[0] = 0;
        }
        int in = mi_in_match();
        if (in != was_in) {                               /* a match began (or a saved one was loaded): its start */
            double sec = in ? mi_match_seconds() : 0;
            was_in = in;
            start = (long long)time(NULL) - (long long)(sec > 0 ? sec : 0);
        }
        char details[192], state[192];
        if (in && g_epoch >= 1 && g_epoch <= 14) {
            wchar_t an[64];
            techtree_age_name(g_epoch, an, 64);
            json_utf8(an, details, sizeof details);
            int role = net_role(), np = graphs_player_count();
            const char *kind = role ? "Multiplayer" : "Single player";
            if (np >= 2) snprintf(state, sizeof state, "%s \xc2\xb7 %d players", kind, np);
            else snprintf(state, sizeof state, "%s", kind);
        } else {
            snprintf(details, sizeof details, "In the menus");
            state[0] = 0;
        }
        char act[1024];
        snprintf(act, sizeof act,
                 "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{\"details\":\"%s\"%s%s%s,"
                 "\"timestamps\":{\"start\":%lld},\"assets\":{\"large_image\":\"logo\",\"large_text\":\"Empire Earth Re-Vision\"}}},"
                 "\"nonce\":\"rv%lu\"}",
                 GetCurrentProcessId(), details, state[0] ? ",\"state\":\"" : "", state, state[0] ? "\"" : "", start, GetTickCount());
        drain();
        /* the nonce changes each time: compare the text without it */
        char *cut = strstr(act, "\"nonce\"");
        size_t keep = cut ? (size_t)(cut - act) : strlen(act);
        if (keep < sizeof last && strncmp(last, act, keep) == 0 && last[keep] == 0) continue;
        if (!send_frame(1, act)) { ee_log("discord: disconnected"); disconnect(); continue; }
        memcpy(last, act, keep); last[keep] = 0;
    }
    return 0;
}

void discord_start(void)
{
    char ini[MAX_PATH], exe[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Discord", "Status", 1, ini)) return;
    GetPrivateProfileStringA("Discord", "ClientId", "", s_id, sizeof s_id, ini);
    for (char *c = s_id; *c; c++) if (*c < '0' || *c > '9') { s_id[0] = 0; break; }
    if (!s_id[0]) return;
    GetModuleFileNameA(NULL, exe, sizeof exe);
    const char *b = strrchr(exe, '\\');
    if (!b || _stricmp(b + 1, "Empire Earth.exe")) return;          /* not The Art of Conquest */
    char neo[MAX_PATH];
    snprintf(neo, sizeof neo, "%s\\neoee.dll", g_dir);
    if (GetFileAttributesA(neo) != INVALID_FILE_ATTRIBUTES && !GetPrivateProfileIntA("Discord", "OnNeoEE", 0, ini)) {
        ee_log("discord: off on NeoEE's copy (NeoEE shows its own status)");
        return;
    }
    HANDLE t = CreateThread(NULL, 0, discord_thread, NULL, 0, NULL);
    if (t) CloseHandle(t);
    ee_log("discord: status on (application %s)", s_id);
}
