/* ------------------------------------------------------------------ 3.7: repair */
/* Things that can undo Re-Vision after it was installed - NeoEE's updater above all, which puts its own
   Empire Earth.exe and files back - are checked at every start of the launcher:
     exe     Empire Earth.exe lost its "large address aware" flag (the game then runs out of memory with
             Re-Vision's textures), or the GOG / Gold exe lost Re-Vision's patches (menus, zoom, sound fade)
     dll     EE2KDisplay.dll (the Re-Vision Renderer) is gone: Setup keeps a copy in EE2K\repair
     rast    the game's registry names another renderer, so Re-Vision's is not used
     ui      Data\db\dbui*.dat are not Re-Vision's (menus and HUD in the old look, or broken)
     ini     ee2k_renderer.ini is gone
     files   files Setup installed are missing (only Setup can bring those back)
   The launcher shows what it found in gold above the buttons; a click on it repairs everything it can. The
   program folder parts (the exe and the DLL) need administrator rights in Program Files: Windows asks once. */
enum { RP_EXE = 1, RP_DLL = 2, RP_RAST = 4, RP_UI = 8, RP_INI = 16, RP_FILES = 32 };

static int g_missing;                /* files from Setup's list that are gone */

static const struct { DWORD va; BYTE old[4], neu[4]; } exe_patches[] = {    /* as ee2k_install.ps1 */
    { 0x538B38, { 0x00, 0x03, 0x00, 0x00 }, { 0xa0, 0x05, 0x00, 0x00 } }, { 0x538B3D, { 0x00, 0x04, 0x00, 0x00 }, { 0x00, 0x0a, 0x00, 0x00 } },
    { 0x65F2F9, { 0x00, 0x03, 0x00, 0x00 }, { 0xa0, 0x05, 0x00, 0x00 } }, { 0x65F304, { 0x00, 0x04, 0x00, 0x00 }, { 0x00, 0x0a, 0x00, 0x00 } },
    { 0x65FAC9, { 0x00, 0x03, 0x00, 0x00 }, { 0xa0, 0x05, 0x00, 0x00 } }, { 0x65FACE, { 0x00, 0x04, 0x00, 0x00 }, { 0x00, 0x0a, 0x00, 0x00 } },
    { 0x661358, { 0x00, 0x03, 0x00, 0x00 }, { 0xa0, 0x05, 0x00, 0x00 } }, { 0x66135D, { 0x00, 0x04, 0x00, 0x00 }, { 0x00, 0x0a, 0x00, 0x00 } },
    { 0x82C700, { 0x00, 0x00, 0xa4, 0xc1 }, { 0x00, 0x00, 0x28, 0xc2 } }, { 0x82C704, { 0x00, 0x00, 0x0c, 0x42 }, { 0x00, 0x00, 0x68, 0x42 } },
    { 0x833AFC, { 0x00, 0x00, 0xd8, 0x41 }, { 0xb0, 0xf8, 0x32, 0x42 } }, { 0x833B00, { 0x00, 0x00, 0x0c, 0x42 }, { 0x00, 0x00, 0x68, 0x42 } },
    { 0x833B04, { 0x00, 0x00, 0x00, 0x3e }, { 0x96, 0x7b, 0x9a, 0x3d } },
};

static BYTE *read_all(const wchar_t *p, long *size)
{
    FILE *f = _wfopen(p, L"rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    BYTE *b = n > 0 && n < 64 * 1024 * 1024 ? malloc((size_t)n) : NULL;
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = NULL; }
    fclose(f);
    if (size) *size = n;
    return b;
}
static long pe_offset(const BYTE *b, long n, DWORD va)
{
    if (n < 0x400) return -1;
    long pe = *(const LONG *)(b + 0x3c);
    if (pe <= 0 || pe + 0x200 > n) return -1;
    int ns = *(const WORD *)(b + pe + 6), opt = *(const WORD *)(b + pe + 20);
    DWORD rva = va - 0x400000;
    for (int i = 0; i < ns; i++) {
        const BYTE *s = b + pe + 24 + opt + 40 * i;
        DWORD sva = *(const DWORD *)(s + 12), raw = *(const DWORD *)(s + 16), ptr = *(const DWORD *)(s + 20);
        if (rva >= sva && rva + 4 <= sva + raw) return (long)(ptr + rva - sva);
    }
    return -1;
}
/* 0 = all right, 1 = needs fixing, -1 = not this game build. fix: change the bytes in b */
static int exe_state(BYTE *b, long n, int fix)
{
    long pe = *(const LONG *)(b + 0x3c);
    if (pe <= 0 || pe + 0x18 > n) return -1;
    int need = 0;
    if (!(b[pe + 0x16] & 0x20)) { need = 1; if (fix) b[pe + 0x16] |= 0x20; }
    if (!game_is_neoee()) {                                  /* NeoEE: only the memory flag (see ee2k_install.ps1) */
        for (size_t i = 0; i < sizeof exe_patches / sizeof exe_patches[0]; i++) {
            long o = pe_offset(b, n, exe_patches[i].va);
            if (o < 0 || o + 4 > n) continue;
            if (!memcmp(b + o, exe_patches[i].old, 4)) { need = 1; if (fix) memcpy(b + o, exe_patches[i].neu, 4); }
        }
    }
    return need;
}

static int ui_is_ours(void)
{
    wchar_t p[MAX_PATH], set[MAX_PATH], s2[MAX_PATH];
    int hud = hud_vals[rows[R_HUD].sel >= 0 ? rows[R_HUD].sel : 0];
    int scr = rows[R_SCREEN].sel;
    if (!screen_set(scr >= 0 ? scr : 1, hud, set) && !screen_set(1, hud, set)) return 1;     /* nothing to compare with */
    static const wchar_t *marked[2] = { L"dbuiback.dat", L"dbuicontrols.dat" };
    for (int i = 0; i < 2; i++) {                            /* Re-Vision's own textures are named ee2k_... */
        _snwprintf(p, MAX_PATH, L"%s\\Data\\db\\%s", g_dir, marked[i]);
        long n = 0;
        BYTE *b = read_all(p, &n);
        int ok = 0;
        for (long k = 0; b && k + 5 < n && !ok; k++) ok = !memcmp(b + k, "ee2k_", 5);
        free(b);
        if (!ok) return 0;
    }
    static const wchar_t *same[2] = { L"dbuifonts.dat", L"dbuiforms.dat" };
    for (int i = 0; i < 2; i++) {
        _snwprintf(p, MAX_PATH, L"%s\\Data\\db\\%s", g_dir, same[i]);
        _snwprintf(s2, MAX_PATH, L"%s\\%s", set, same[i]);
        if (!exists(p) || !same_file(p, s2)) return 0;
    }
    return 1;
}

static void repair_check(void)
{
    wchar_t p[MAX_PATH], q[MAX_PATH];
    g_repair = 0; g_missing = 0;
    path(p, L"EE2K-backup\\manifest.txt");
    FILE *mf = _wfopen(p, L"rb");
    if (!mf) return;                                         /* not installed by Setup */
    char line[600];
    while (fgets(line, sizeof line, mf)) {
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ')) line[--n] = 0;
        if (!n || (unsigned char)line[0] == 0xef) continue;
        if (!_stricmp(line, "Data\\db\\dbtechtree.dat") || !_stricmp(line, "Data/db/dbtechtree.dat") ||
            !_stricmp(line, "ee2k_renderer.ini") || !_stricmp(line, "WONLobby.cfg")) continue;   /* switched by the launcher */
        wchar_t w[600];
        MultiByteToWideChar(CP_UTF8, 0, line, -1, w, 600);
        for (wchar_t *c = w; *c; c++) if (*c == L'/') *c = L'\\';
        _snwprintf(q, MAX_PATH, L"%s\\%s", g_dir, w);
        if (!exists(q)) g_missing++;
    }
    fclose(mf);
    path(p, L"Empire Earth.exe");
    long n = 0;
    BYTE *b = read_all(p, &n);
    if (b && exe_state(b, n, 0) > 0) g_repair |= RP_EXE;
    free(b);
    path(p, L"EE2KDisplay.dll");
    if (!exists(p)) g_repair |= RP_DLL;
    if (g_renderer_other) g_repair |= RP_RAST;
    if (!ui_is_ours()) g_repair |= RP_UI;
    if (!exists(g_ini)) g_repair |= RP_INI;
    if (g_missing > (g_repair & RP_DLL ? 1 : 0)) g_repair |= RP_FILES;
    if (!g_repair) return;
    wchar_t what[160] = L"";
    if (g_repair & RP_EXE) wcscat(what, L"game's exe, ");
    if (g_repair & (RP_DLL | RP_RAST)) wcscat(what, L"renderer, ");
    if (g_repair & RP_UI) wcscat(what, L"menus and HUD, ");
    if (g_repair & RP_INI) wcscat(what, L"settings file, ");
    if (g_repair & RP_FILES) _snwprintf(what + wcslen(what), 40, L"%d missing files, ", g_missing);
    what[wcslen(what) - 2] = 0;
    _snwprintf(g_status, 256, L"Re-Vision needs a repair (%s) - click here", what);
}

/* the parts in the program folder; run as administrator when Windows asks for it (--repair-admin) */
static int repair_program_files(void)
{
    wchar_t p[MAX_PATH], src[MAX_PATH];
    int ok = 1;
    path(p, L"Empire Earth.exe");
    long n = 0;
    BYTE *b = read_all(p, &n);
    if (b && exe_state(b, n, 0) > 0) {
        exe_state(b, n, 1);
        wchar_t tmp[MAX_PATH];
        path(tmp, L"Empire Earth.exe.rv-new");
        FILE *f = _wfopen(tmp, L"wb");
        if (f && fwrite(b, 1, (size_t)n, f) == (size_t)n) {
            fclose(f);
            if (!MoveFileExW(tmp, p, MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(tmp); ok = 0; }
        } else { if (f) fclose(f); DeleteFileW(tmp); ok = 0; }
    }
    free(b);
    path(p, L"EE2KDisplay.dll");
    path(src, L"EE2K\\repair\\EE2KDisplay.dll");
    if (!exists(p) && (!exists(src) || !CopyFileW(src, p, FALSE))) ok = 0;
    return ok;
}

static void repair_now(HWND h)
{
    int fixed = 0, failed = 0;
    if (g_repair & (RP_EXE | RP_DLL)) {
        if (g_from_game) failed |= RP_EXE;                   /* the game is running: its exe cannot change now */
        else if (repair_program_files()) fixed |= g_repair & (RP_EXE | RP_DLL);
        else {                                               /* Program Files: once more as administrator */
            wchar_t self[MAX_PATH];
            GetModuleFileNameW(NULL, self, MAX_PATH);
            SHELLEXECUTEINFOW se;
            memset(&se, 0, sizeof se);
            se.cbSize = sizeof se;
            se.fMask = SEE_MASK_NOCLOSEPROCESS;
            se.hwnd = h;
            se.lpVerb = L"runas";
            se.lpFile = self;
            se.lpParameters = L"--repair-admin";
            se.lpDirectory = g_dir;
            se.nShow = SW_HIDE;
            DWORD code = 1;
            if (ShellExecuteExW(&se) && se.hProcess) {
                WaitForSingleObject(se.hProcess, 60000);
                GetExitCodeProcess(se.hProcess, &code);
                CloseHandle(se.hProcess);
            }
            if (!code) fixed |= g_repair & (RP_EXE | RP_DLL); else failed |= g_repair & (RP_EXE | RP_DLL);
        }
    }
    if (g_repair & RP_INI) {
        wchar_t def[MAX_PATH];
        path(def, L"EE2K\\ee2k_renderer.default.ini");
        if (exists(def) && CopyFileW(def, g_ini, FALSE)) fixed |= RP_INI; else failed |= RP_INI;
    }
    if (g_repair & RP_RAST) {
        HKEY k;
        if (!RegCreateKeyExW(HKEY_CURRENT_USER, gkey(), 0, NULL, 0, KEY_WRITE, NULL, &k, NULL)) {
            const wchar_t *v = REN_NAME;
            RegSetValueExW(k, L"Rasterizer Name", 0, REG_SZ, (const BYTE *)v, (DWORD)((wcslen(v) + 1) * sizeof(wchar_t)));
            RegCloseKey(k);
            g_renderer_other = 0;
            if (rows[R_RENDERER].sel < 0) rows[R_RENDERER].sel = 0;
            fixed |= RP_RAST;
        } else failed |= RP_RAST;
    }
    if (g_repair & RP_UI) {
        wchar_t set[MAX_PATH], to[MAX_PATH];
        int hud = hud_vals[rows[R_HUD].sel >= 0 ? rows[R_HUD].sel : 0];
        int scr = rows[R_SCREEN].sel;
        path(to, L"Data\\db");
        if ((screen_set(scr >= 0 ? scr : 1, hud, set) || screen_set(1, hud, set)) && ensure_writable() &&
            copy_set(set, to, L"dbui*.dat") >= 3) { neoee_ui_rules(); fixed |= RP_UI; }
        else failed |= RP_UI;
    }
    if (g_repair & RP_FILES) failed |= RP_FILES;
    if (!failed) _snwprintf(g_status, 256, L"Repaired - Re-Vision is complete again.");
    else if (failed & RP_FILES)
        _snwprintf(g_status, 256, L"%s %d Re-Vision files are missing: run Re-Vision Setup again to put them back.",
                   fixed ? L"Repaired what the launcher can." : L"", g_missing);
    else if ((failed & RP_EXE) && g_from_game)
        _snwprintf(g_status, 256, L"Close the game and open the launcher again to repair Empire Earth.exe.");
    else _snwprintf(g_status, 256, L"Could not repair everything (Windows refused the change) - run Re-Vision Setup again.");
    g_repair = failed & RP_FILES ? RP_FILES : 0;
    if (failed & ~RP_FILES) g_repair = failed;
    InvalidateRect(h, NULL, FALSE);
}
