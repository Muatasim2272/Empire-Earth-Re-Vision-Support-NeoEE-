/* hotkeys.inc - Re-Vision 3.9.3 (#24): the unit commands' keys.
 *
 * The game has no hotkey file: each button in db\dbButtons.dat names its key (a letter, by its number in
 * dbuihotkey.dat: 1 = A ... 26 = Z). The unit commands are the buttons in the command row (position 46):
 * Stop, Attack Ground, Patrol, Unload, Garrison ... This page changes their letters: it writes
 * Data\db\dbButtons.dat (which the game reads instead of the one in its archive), a copy of the original
 * with only those numbers changed. The renderer then takes the file out of the game's data check again
 * (net.c), so online play is as before. With every key back to the game's own the file is removed.
 *   EE2K\hotkeys\dbbuttons.original.dat   the game's own file (from Setup)
 *   EE2K\hotkeys\dbbuttons.base.dat       what Data\db\dbButtons.dat was before (another mod's), if anything
 *   EE2K\hotkeys\active.txt               "base_loose=0|1": this page's file is in place
 */
#define HK_REC 224                          /* one button: name 100, texture 100, 6 numbers */
#define HK_POS 216                          /* ButtonPosition */
#define HK_KEY 220                          /* the key: 1..26 = A..Z */
#define HK_MAX 32

static int g_page;                          /* 1: the hotkeys page */
static int g_hk_n, g_hk_wait = -1, g_hk_hover = -1, g_hk_ok;
static int g_hk_rec[HK_MAX], g_hk_key[HK_MAX], g_hk_def[HK_MAX];
static wchar_t g_hk_name[HK_MAX][40];
static BYTE *g_hk_base;
static DWORD g_hk_size;
static wchar_t g_hk_msg[200];

static BYTE *hk_read(const wchar_t *p, DWORD *n)
{
    HANDLE f = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    DWORD sz = GetFileSize(f, NULL), got = 0;
    BYTE *b = sz && sz < (16u << 20) ? malloc(sz) : NULL;
    if (b && (!ReadFile(f, b, sz, &got, NULL) || got != sz)) { free(b); b = NULL; }
    CloseHandle(f);
    if (b) *n = sz;
    return b;
}
static int hk_write(const wchar_t *p, const BYTE *b, DWORD n)
{
    HANDLE f = CreateFileW(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    DWORD w = 0;
    int ok = WriteFile(f, b, n, &w, NULL) && w == n;
    CloseHandle(f);
    return ok;
}
static int hk_valid(const BYTE *b, DWORD n)
{
    return b && n >= 4 && *(const DWORD *)b > 0 && 4 + (size_t)*(const DWORD *)b * HK_REC == n;
}

static void hk_load(void)
{
    wchar_t p[MAX_PATH], cur[MAX_PATH], act[MAX_PATH];
    free(g_hk_base); g_hk_base = NULL; g_hk_n = 0; g_hk_ok = 0;
    path(act, L"EE2K\\hotkeys\\active.txt");
    path(cur, L"Data\\db\\dbButtons.dat");
    path(p, L"EE2K\\hotkeys\\dbbuttons.base.dat");
    int active = exists(act);
    if (active && exists(p)) g_hk_base = hk_read(p, &g_hk_size);          /* another mod's file was there before */
    else if (!active && exists(cur)) g_hk_base = hk_read(cur, &g_hk_size); /* another mod's file is there now */
    if (!g_hk_base) { path(p, L"EE2K\\hotkeys\\dbbuttons.original.dat"); g_hk_base = hk_read(p, &g_hk_size); }
    if (!hk_valid(g_hk_base, g_hk_size)) { free(g_hk_base); g_hk_base = NULL; return; }
    DWORD cn = 0;
    BYTE *now = active ? hk_read(cur, &cn) : NULL;
    if (now && cn != g_hk_size) { free(now); now = NULL; }
    DWORD count = *(DWORD *)g_hk_base;
    for (DWORD i = 0; i < count && g_hk_n < HK_MAX; i++) {
        const BYTE *r = g_hk_base + 4 + (size_t)i * HK_REC;
        int pos = *(const int *)(r + HK_POS), key = *(const int *)(r + HK_KEY);
        if (pos != 46 || key < 1 || key > 26 || !r[0]) continue;
        int k = g_hk_n++;
        g_hk_rec[k] = (int)i;
        g_hk_def[k] = key;
        g_hk_key[k] = now ? *(const int *)(now + 4 + (size_t)i * HK_REC + HK_KEY) : key;
        if (g_hk_key[k] < 1 || g_hk_key[k] > 26) g_hk_key[k] = key;
        char nm[101];
        memcpy(nm, r, 100); nm[100] = 0;
        char *q = strstr(nm, " (populate)");
        if (q) *q = 0;
        MultiByteToWideChar(CP_ACP, 0, nm, -1, g_hk_name[k], 40);
    }
    free(now);
    g_hk_ok = g_hk_n > 0;
}

/* writes Data\db\dbButtons.dat (or takes it away when every key is the game's own) */
static int hk_save(void)
{
    wchar_t cur[MAX_PATH], act[MAX_PATH], base[MAX_PATH], dir[MAX_PATH];
    path(cur, L"Data\\db\\dbButtons.dat");
    path(act, L"EE2K\\hotkeys\\active.txt");
    path(base, L"EE2K\\hotkeys\\dbbuttons.base.dat");
    path(dir, L"EE2K\\hotkeys");
    CreateDirectoryW(dir, NULL);
    int same = 1, active = exists(act);
    for (int k = 0; k < g_hk_n; k++) if (g_hk_key[k] != g_hk_def[k]) same = 0;
    if (same) {
        if (!active) return 1;
        int ok = 1;
        if (exists(base)) ok = CopyFileW(base, cur, FALSE) && DeleteFileW(base);    /* the other mod's file back */
        else ok = DeleteFileW(cur) || !exists(cur);
        if (ok) DeleteFileW(act);
        return ok;
    }
    if (!active && exists(cur) && !CopyFileW(cur, base, FALSE)) return 0;           /* keep the other mod's file */
    BYTE *b = malloc(g_hk_size);
    if (!b) return 0;
    memcpy(b, g_hk_base, g_hk_size);
    for (int k = 0; k < g_hk_n; k++) *(int *)(b + 4 + (size_t)g_hk_rec[k] * HK_REC + HK_KEY) = g_hk_key[k];
    int ok = hk_write(cur, b, g_hk_size);
    free(b);
    if (ok && !active) {
        char line[32];
        snprintf(line, sizeof line, "base_loose=%d\r\n", exists(base) ? 1 : 0);
        ok = hk_write(act, (const BYTE *)line, (DWORD)strlen(line));
    }
    return ok;
}

static void hk_open(void)
{
    hk_load();
    g_hk_wait = -1; g_hk_hover = -1; g_hk_msg[0] = 0;
    if (!g_hk_ok) _snwprintf(g_hk_msg, 200, L"The game's button list was not found (EE2K\\hotkeys): run Re-Vision Setup again.");
    g_page = 1;
}

/* layout (logical pixels): three columns of commands */
#define HK_Y0 200
#define HK_RH 50
static void hk_cell(int k, float *x, float *y, float *w)
{
    int rows = (g_hk_n + 2) / 3;
    float cw = (LW - 88 - 2 * 24) / 3.0f;
    *x = 44 + (k / rows) * (cw + 24); *y = HK_Y0 + (k % rows) * HK_RH; *w = cw;
}
static void hk_btn(int b, float *x, float *y, float *w, float *h)    /* 0: back, 1: the game's keys */
{
    if (b == 0) { *x = LW - 44 - 230; *y = LH - 76; *w = 230; *h = 50; }
    else { *x = LW - 44 - 230 - 14 - 200; *y = LH - 76; *w = 200; *h = 50; }
}
/* what is under the pointer: 0..n-1 a key, 100 back, 101 the game's keys, -1 nothing */
static int hk_hit(int mx, int my)
{
    float x = mx / g_scale, y = my / g_scale, cx, cy, cw, bh;
    for (int k = 0; k < g_hk_n; k++) { hk_cell(k, &cx, &cy, &cw); if (inside(x, y, cx + cw - 64, cy + 6, 56, 34)) return k; }
    for (int b = 0; b < 2; b++) { hk_btn(b, &cx, &cy, &cw, &bh); if (inside(x, y, cx, cy, cw, bh)) return 100 + b; }
    return -1;
}

static void hk_paint(void)
{
    round_rect(20, 96, LW - 40, LH - 116, 14, 0x0a1426, 255, 0x22384f, 255, 1);
    text(f_label, 0xf0c16a, 44, 112, 600, 30, DT_LEFT | DT_SINGLELINE, L"HOTKEYS  \x00b7  UNIT COMMANDS");
    text(f_hint, 0xb8c7dc, 44, 146, LW - 88, 44, DT_LEFT | DT_WORDBREAK,
         L"Click a key, then press the new letter (A to Z). Backspace puts the game's own key back, Esc keeps it. "
         L"Saved at once; the game uses it from its next start. Online play is not affected.");
    float x, y, w, h;
    for (int k = 0; k < g_hk_n; k++) {
        hk_cell(k, &x, &y, &w);
        int dup = 0;
        for (int j = 0; j < g_hk_n; j++) if (j != k && g_hk_key[j] == g_hk_key[k]) dup = 1;
        int changed = g_hk_key[k] != g_hk_def[k], wait = g_hk_wait == k, hov = g_hk_hover == k;
        text(f_small, 0xd8e2ee, x, y + 6, w - 76, 34, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, g_hk_name[k]);
        round_rect(x + w - 64, y + 6, 56, 34, 8, wait ? 0x24507a : hov ? 0x183a5c : 0x0f2036, 255,
                   wait ? 0xf0c16a : changed ? 0x5dc8d2 : 0x2a4560, 255, wait || changed ? 2 : 1);
        wchar_t kl[8];
        if (wait) wcscpy(kl, L"?");
        else _snwprintf(kl, 8, L"%c", L'A' + g_hk_key[k] - 1);
        text(f_btn, wait ? 0xf0c16a : dup ? 0xf0c16a : 0xffffff, x + w - 64, y + 6, 56, 34, DT_CENTER | DT_VCENTER | DT_SINGLELINE, kl);
        if (k % ((g_hk_n + 2) / 3) != (g_hk_n + 2) / 3 - 1) round_rect(x, y + HK_RH - 2, w, 1, 0, 0x16283e, 255, 0, 0, 0);
    }
    {   /* what the gold letters mean, or what went wrong */
        int rows = (g_hk_n + 2) / 3;
        float ty = HK_Y0 + rows * HK_RH + 18;
        const wchar_t *t = g_hk_msg[0] ? g_hk_msg :
            L"A gold letter is used by more than one command. That is fine for commands of different units (the game has "
            L"Patrol and Fighter Rally Point both on Z); two commands of the same unit on one key: the first one wins.";
        text(f_hint, g_hk_msg[0] ? 0xf0c16a : 0x7d8ea6, 44, ty, LW - 88, 60, DT_LEFT | DT_WORDBREAK, t);
    }
    hk_btn(1, &x, &y, &w, &h);
    round_rect(x, y, w, h, 10, g_hk_hover == 101 ? 0x13263f : 0x0c1729, 255, 0x2a4560, 255, 1);
    text(f_btn, g_hk_hover == 101 ? 0xffffff : 0xa9b8cc, x, y, w, h, DT_CENTER | DT_VCENTER | DT_SINGLELINE, L"Game's keys");
    hk_btn(0, &x, &y, &w, &h);
    round_rect(x, y, w, h, 10, g_hk_hover == 100 ? 0x24507a : 0x183a5c, 255, 0xf0c16a, 255, 2);
    text(f_btn, 0xfff4d6, x, y, w, h, DT_CENTER | DT_VCENTER | DT_SINGLELINE, L"BACK");
}

static void hk_saved(void)
{
    if (hk_save()) g_hk_msg[0] = 0;
    else _snwprintf(g_hk_msg, 200, L"Windows did not let the launcher save the keys in Data\\db. Run Re-Vision Setup again "
                    L"(it sets the permissions), then try once more.");
}
static void hk_click(HWND h, int mx, int my)
{
    int k = hk_hit(mx, my);
    if (k == 100) { g_page = 0; g_hk_wait = -1; }
    else if (k == 101) { for (int i = 0; i < g_hk_n; i++) g_hk_key[i] = g_hk_def[i]; g_hk_wait = -1; hk_saved(); }
    else if (k >= 0 && k < g_hk_n) g_hk_wait = g_hk_wait == k ? -1 : k;
    else g_hk_wait = -1;
    InvalidateRect(h, NULL, FALSE);
}
/* 1: the key was for this page */
static int hk_key(HWND h, WPARAM vk)
{
    if (g_hk_wait >= 0) {
        if (vk >= 'A' && vk <= 'Z') { g_hk_key[g_hk_wait] = (int)(vk - 'A' + 1); g_hk_wait = -1; hk_saved(); }
        else if (vk == VK_BACK) { g_hk_key[g_hk_wait] = g_hk_def[g_hk_wait]; g_hk_wait = -1; hk_saved(); }
        else if (vk == VK_ESCAPE) g_hk_wait = -1;
        InvalidateRect(h, NULL, FALSE);
        return 1;
    }
    if (vk == VK_ESCAPE) { g_page = 0; InvalidateRect(h, NULL, FALSE); return 1; }
    return 0;
}
