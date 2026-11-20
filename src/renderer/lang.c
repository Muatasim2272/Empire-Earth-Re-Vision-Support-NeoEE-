/* lang.c - Re-Vision 3.4: "Age" instead of "Epoch" in the game's text
 *
 * Every text the game shows comes from the string table of Language.dll. The launcher changes the
 * file (see launcher.c); this is the backup for a Language.dll that came later (NeoEE, a language
 * pack): its string blocks are rewritten in memory: "Epoch Bronze" becomes "Bronze Age", "Starting Epoch"
 * "Starting Age", "Epochs" "Ages", and so on. The new text is always shorter, so each block of 16
 * strings is rebuilt in its own place (the rest of the block is filled with zeros, which the
 * string-table reader never looks at). The file on disk is not changed, so the same works with the
 * GOG Language.dll and with the ones of NeoEE or other language versions; only English words are
 * replaced. The game's internal names in its database stay as they are.
 */
#include "d3d11_backend.h"
#include <wchar.h>

/* "Epoch <Name>" (the tech tree's names of the ages): "<Name> Age"; "Epoch Atomic - WW1": "Atomic Age - WW1" */
static int rename_age(const wchar_t *s, wchar_t *o, int max)
{
    if (wcsncmp(s, L"Epoch ", 6)) return 0;
    const wchar_t *name = s + 6;
    if (!*name || !iswupper(*name) || (name[0] == L'1' || iswdigit(*name))) return 0;
    const wchar_t *dash = wcsstr(name, L" - ");
    int nl = dash ? (int)(dash - name) : (int)wcslen(name);
    for (int i = 0; i < nl; i++) if (!iswalpha(name[i]) && name[i] != L' ') return 0;
    if (nl > 24) return 0;
    _snwprintf(o, max, L"%.*ls Age%ls", nl, name, dash ? dash : L"");
    o[max - 1] = 0;
    return 1;
}

static void replace_all(wchar_t *s, int max, const wchar_t *from, const wchar_t *to)
{
    size_t fl = wcslen(from), tl = wcslen(to);
    for (wchar_t *p = s; (p = wcsstr(p, from)); ) {
        int word_start = p == s || !iswalpha(p[-1]);
        if (!word_start) { p += fl; continue; }
        size_t rest = wcslen(p + fl);
        if ((size_t)(p - s) + tl + rest + 1 > (size_t)max) return;
        memmove(p + tl, p + fl, (rest + 1) * sizeof(wchar_t));
        memcpy(p, to, tl * sizeof(wchar_t));
        p += tl;
    }
}

/* the new text of one string; returns 1 when it changed */
static int age_text(const wchar_t *in, int len, wchar_t *out, int max)
{
    if (len >= max) return 0;
    wchar_t s[1024];
    memcpy(s, in, len * sizeof(wchar_t));
    s[len] = 0;
    if (!wcsstr(s, L"Epoch") && !wcsstr(s, L"EPOCH") && !wcsstr(s, L"epoch")) return 0;
    if (!rename_age(s, out, max)) wcscpy(out, s);
    replace_all(out, max, L"Epochs", L"Ages");
    replace_all(out, max, L"Epoch", L"Age");
    replace_all(out, max, L"EPOCHS", L"AGES");
    replace_all(out, max, L"EPOCH", L"AGE");
    replace_all(out, max, L"epochs", L"ages");
    replace_all(out, max, L"epoch", L"age");
    return wcscmp(out, s) != 0;
}

static int patch_block(BYTE *data, DWORD size)
{
    /* 16 strings: a WORD length, then that many UTF-16 characters */
    WORD *p = (WORD *)data, *end = (WORD *)(data + size);
    static WORD nb[16384];
    WORD *q = nb;
    int changed = 0;
    for (int i = 0; i < 16; i++) {
        if (p >= end) return 0;
        int len = *p;
        if (p + 1 + len > end) return 0;
        wchar_t nt[1024];
        if (len && age_text((const wchar_t *)(p + 1), len, nt, 1024)) {
            int nl = (int)wcslen(nt);
            *q++ = (WORD)nl;
            memcpy(q, nt, nl * 2); q += nl;
            changed++;
        } else {
            *q++ = (WORD)len;
            memcpy(q, p + 1, len * 2); q += len;
        }
        p += 1 + len;
    }
    if (!changed) return 0;
    DWORD nsz = (DWORD)((BYTE *)q - (BYTE *)nb);
    if (nsz > size) return 0;                         /* never longer: leave the block as it is */
    DWORD old;
    if (!VirtualProtect(data, size, PAGE_READWRITE, &old)) return 0;
    memcpy(data, nb, nsz);
    memset(data + nsz, 0, size - nsz);
    VirtualProtect(data, size, old, &old);
    return changed;
}

static int s_done;
void lang_patch(void)
{
    if (s_done) return;
    HMODULE h = GetModuleHandleA("Language.dll");
    if (!h) return;
    s_done = 1;
    char ini[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Text", "AgeNotEpoch", 1, ini)) { ee_log("text: \"Epoch\" kept (AgeNotEpoch=0)"); return; }
    BYTE *b = (BYTE *)h;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_RESOURCE];
    if (!dir.VirtualAddress) return;
    BYTE *root = b + dir.VirtualAddress;
    IMAGE_RESOURCE_DIRECTORY *rd = (IMAGE_RESOURCE_DIRECTORY *)root;
    IMAGE_RESOURCE_DIRECTORY_ENTRY *te = (IMAGE_RESOURCE_DIRECTORY_ENTRY *)(rd + 1);
    int total = 0;
    for (int t = 0; t < rd->NumberOfNamedEntries + rd->NumberOfIdEntries; t++) {
        if (te[t].NameIsString || te[t].Id != 6 || !te[t].DataIsDirectory) continue;      /* RT_STRING */
        IMAGE_RESOURCE_DIRECTORY *nd = (IMAGE_RESOURCE_DIRECTORY *)(root + te[t].OffsetToDirectory);
        IMAGE_RESOURCE_DIRECTORY_ENTRY *ne = (IMAGE_RESOURCE_DIRECTORY_ENTRY *)(nd + 1);
        for (int n = 0; n < nd->NumberOfNamedEntries + nd->NumberOfIdEntries; n++) {
            if (!ne[n].DataIsDirectory) continue;
            IMAGE_RESOURCE_DIRECTORY *ld = (IMAGE_RESOURCE_DIRECTORY *)(root + ne[n].OffsetToDirectory);
            IMAGE_RESOURCE_DIRECTORY_ENTRY *le = (IMAGE_RESOURCE_DIRECTORY_ENTRY *)(ld + 1);
            for (int l = 0; l < ld->NumberOfNamedEntries + ld->NumberOfIdEntries; l++) {
                if (le[l].DataIsDirectory) continue;
                IMAGE_RESOURCE_DATA_ENTRY *de = (IMAGE_RESOURCE_DATA_ENTRY *)(root + le[l].OffsetToData);
                total += patch_block(b + de->OffsetToData, de->Size);
            }
        }
    }
    ee_log("text: \"Epoch\" is \"Age\" in %d texts of Language.dll", total);
    if (total) {
        /* The game read its texts before this plugin started, so this start still shows "Epoch" here
           and there: the launcher changes the file itself (Language.dll and the multiplayer room's
           texts), from the next start on. */
        char exe[MAX_PATH], cmd[MAX_PATH + 32];
        snprintf(exe, sizeof exe, "%s\\Re-Vision Launcher.exe", g_dir);
        snprintf(cmd, sizeof cmd, "\"%s\" --age-text", exe);
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        memset(&si, 0, sizeof si);
        si.cb = sizeof si;
        if (GetFileAttributesA(exe) != INVALID_FILE_ATTRIBUTES &&
            CreateProcessA(exe, cmd, NULL, NULL, FALSE, DETACHED_PROCESS, NULL, g_dir, &si, &pi)) {
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            ee_log("text: the launcher changes Language.dll for the next start");
        }
    }
}
