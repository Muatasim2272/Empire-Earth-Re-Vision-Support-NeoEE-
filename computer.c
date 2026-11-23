/* Re-Vision 3.10: the computer players.
 *
 * The game's computer player (EECP...) takes about 125 settings from Data\db\dbcpbehavior.dat. The game loads
 * the file once into a table at 0x8cfa80: one 0x38-byte record per setting, at its ID (0x4d070e). Each record:
 * +0x04 ID, +0x10 first value, +0x1c second value, +0x30 a float (the third value). A computer player copies
 * the values when it is made, at the start of a match (the constructor around 0x431740), so the table can be
 * changed just before a match starts and put back afterwards.
 *
 * The settings' names and help texts are the scenario editor's "Set AI Variable" list (Language.dll strings
 * 28000 + ID and 28500 + ID). Checked in the code: Epoch Frequency (28) is what
 * EECPCivilizationManager::SetNextEpochAdvanceTime reads (cp+0xd58/0xd5c), Research Frequency (15) what
 * EECPResearchManager::SetNextRandomResearchTime reads (cp+0xe04).
 *
 * Re-Vision's values are for single player random maps only: in a network game every PC works out the
 * computer players' moves itself, so all of them need the same values. The game's own values are kept and
 * put back as soon as the match runs (and before any other match starts). */
#include "d3d11_backend.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
void techtree_age_name(int e, wchar_t *out, int n);

#define CP_TABLE 0x8cfa80
#define CP_REC   0x38
#define CP_N     130

typedef struct { int id, at; int iv; float fv; const char *what; int mode; } Tune;   /* at: 0x10, 0x1c or 0x30 (float) */
static const Tune TUNE[] = {
    /* the ages: the game waits 50 to 70 game minutes between two ages (Medium; Easy x1.5, Hard x0.75) */
    { 28, 0x10, 20, 0, "Epoch Frequency min (minutes)" },
    { 28, 0x1c, 30, 0, "Epoch Frequency max (minutes)" },
    { 100, 0x10, 30, 0, "Capitol Upgrade Timer (minutes)" },
    /* research: a new technology every 100 game seconds */
    { 15, 0x10, 50, 0, "Research Frequency (seconds)" },
    /* attacks: the first after 20 to 40 game minutes, then every 14 to 17 */
    { 1, 0x10, 12, 0, "Initial Attack Delay min (minutes)" },
    { 1, 0x1c, 20, 0, "Initial Attack Delay max (minutes)" },
    { 6, 0x10, 8, 0, "Attack Frequency min (minutes)" },
    { 6, 0x1c, 11, 0, "Attack Frequency max (minutes)" },
    { 27, 0x10, 40, 0, "Attack for Revenge (% chance)" },
    { 26, 0x10, 30, 0, "Attack to Claim Resource (% chance)" },
    /* the army: 10 % of the population cap */
    { 43, 0x30, 0, 0.20f, "Number of Military Units to Train (share of the Pop Cap)" },
    /* the economy: new resource sites sooner, drop-off buildings closer to the work */
    { 97, 0x10, 300, 0, "Expansion Timer (seconds)" },
    { 97, 0x1c, 200, 0, "Expansion Timer, second value (seconds)" },
    { 14, 0x10, 25, 0, "Resource Drop-off Distance (tiles squared)" },
    /* Nomad (mode 2): no Town Center at the start - the settlement it builds becomes one at once */
    { 99, 0x10, 1, 0, "Town Center Upgrade Timer (minutes; Nomad)", 2 },
    { 100, 0x10, 8, 0, "Capitol Upgrade Timer (minutes; Nomad)", 2 },
    /* Regicide (mode 3): the king stays home */
    { 51, 0x10, 0, 0, "Hero Usage: heroes in each attack or defense group (Regicide: none)", 3 },
    { 90, 0x30, 0, 0.70f, "Town Guard Percentage (Regicide: more guards at home)", 3 },
};
#define NT ((int)(sizeof TUNE / sizeof TUNE[0]))

static DWORD s_orig[NT];
static int s_ok = -1, s_on;
int net_role(void);

static int table_ok(void)
{
    if (s_ok >= 0) return s_ok;
    s_ok = 0;
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery((void *)CP_TABLE, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    if ((BYTE *)mi.BaseAddress + mi.RegionSize < (BYTE *)(CP_TABLE + CP_REC * CP_N)) return 0;
    /* this game build: the records sit at their IDs */
    static const int check[] = { 1, 6, 14, 15, 26, 27, 28, 43, 97, 100 };
    for (size_t i = 0; i < sizeof check / sizeof check[0]; i++)
        if (*(int *)(CP_TABLE + CP_REC * check[i] + 4) != check[i]) { ee_log("computer players: not this game build, left as they are"); return 0; }
    s_ok = 1;
    return 1;
}
static DWORD *slot(int i) { return (DWORD *)(CP_TABLE + CP_REC * TUNE[i].id + TUNE[i].at); }

/* empty table (the game has not read dbcpbehavior.dat yet): the first ID is 0 */
static int loaded(void) { return *(int *)(CP_TABLE + CP_REC * 28 + 4) == 28 && *(int *)(CP_TABLE + CP_REC * 28 + 0x10) > 0; }

static void put_back(void)
{
    if (!s_on) return;
    for (int i = 0; i < NT; i++) *slot(i) = s_orig[i];
    s_on = 0;
    for (int p = 1; p < 9; p++) {                 /* what the computer players took (log) */
        BYTE *pl = *(BYTE **)(0x918374 + 4 * p);
        MEMORY_BASIC_INFORMATION mi;
        if (!pl || !VirtualQuery(pl + 0xd58, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) continue;
        if ((BYTE *)mi.BaseAddress + mi.RegionSize < pl + 0xe08) continue;
        if (*(unsigned *)(pl + 0xd58) > 1000 || *(unsigned *)(pl + 0xe04) > 10000) continue;       /* not a computer player */
        ee_log("computer players: player %d: ages every %d-%d min, research every %d s, heroes per group %d, town center after %d min", p,
               *(int *)(pl + 0xd5c), *(int *)(pl + 0xd58), *(int *)(pl + 0xe04), *(int *)(pl + 0xd7c), *(int *)(pl + 0xe1c));
    }
    ee_log("computer players: the game's own values are back");
}

/* gamemodes.c: Start was pressed on the game setup screen (single player random map: sp = 1) */
void cp_match_starts(int sp, int mode)
{
    if (!table_ok() || !loaded()) return;
    put_back();
    if (!sp) return;
    char ini[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Computer", "Enabled", 1, ini)) return;      /* for tests: the game's own computer players */
    for (int i = 0; i < NT; i++) s_orig[i] = *slot(i);
    for (int i = 0; i < NT; i++) {
        if (TUNE[i].mode && TUNE[i].mode != mode) continue;
        if (!TUNE[i].mode) for (int j = i + 1; j < NT; j++)            /* a mode's own value wins */
            if (TUNE[j].mode == mode && TUNE[j].id == TUNE[i].id && TUNE[j].at == TUNE[i].at) goto next;
        if (TUNE[i].at == 0x30) *(float *)slot(i) = TUNE[i].fv;
        else *(int *)slot(i) = TUNE[i].iv;
    next:;
    }
    s_on = 1;
    ee_log("computer players: Re-Vision's values for this match (mode %d, %d settings, e.g. a new age every %d-%d game minutes, was %lu-%lu)",
           mode, NT, TUNE[0].iv, TUNE[1].iv, s_orig[0], s_orig[1]);
}

static int rd(const void *p, size_t n)
{
    MEMORY_BASIC_INFORMATION mi;
    if (!p || !VirtualQuery(p, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    return (const BYTE *)mi.BaseAddress + mi.RegionSize >= (const BYTE *)p + n;
}
/* [Debug] CpWatch=1: every game minute, what each player has (tests of the computer players) */
static void watch(void)
{
    static int on = -1;
    static double last;
    if (on < 0) { char ini[MAX_PATH]; snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir); on = GetPrivateProfileIntA("Debug", "CpWatch", 0, ini); }
    if (!on) return;
    BYTE *w = *(BYTE **)0x919774;
    if (!rd(w, 0x98)) return;
    double ms = *(float *)(w + 0x94);
    if (ms < last) last = 0;
    if (ms - last < 60000.0) return;
    last = ms;
    for (int p = 1; p < 9; p++) {
        BYTE *pl = rd((void *)(0x918374 + 4 * p), 4) ? *(BYTE **)(0x918374 + 4 * p) : NULL;
        if (!pl || !rd(pl + 0x450, 4) || !rd(pl + 0x4a8, 0x200)) continue;
        int cit = 0, units = 0, cap = 0, tc = 0, set = 0, house = 0, g = 0;
        for (BYTE *e = *(BYTE **)(pl + 0x450); e && g < 20000; e = *(BYTE **)(e + 0x0c), g++) {
            if (!rd(e, 0x40)) break;
            BYTE *u = *(BYTE **)(e + 0x30), *t = *(BYTE **)(e + 0x2c);
            if (!u || !*(DWORD *)(e + 0x14) || !rd(t + 0x4b4, 8)) continue;
            int fam = *(int *)(t + 0x4b4), id = *(int *)(t + 0x4b8);
            units++;
            if (fam == 6 || fam == 0x16) cit++;
            if (id == 41) cap++; else if (id == 35) tc++; else if (id == 43) set++; else if (id == 37) house++;
        }
        int ages = rd(pl + 0x4a8 + 24 * 12 + 0x28, 4) ? *(int *)(pl + 0x4a8 + 24 * 12 + 0x28) : -1;   /* statistic 12: the age */
        int *res = rd(pl + 0xaf8, 20) ? (int *)(pl + 0xaf8) : NULL;
        ee_log("cpwatch %.0f min: player %d: %d units, %d citizens, capitol %d, town centers %d, settlements %d, houses %d, "
               "age %d, food %d wood %d stone %d gold %d iron %d", ms / 60000, p, units, cit, cap, tc, set, house, ages,
               res ? res[0] : -1, res ? res[1] : -1, res ? res[2] : -1, res ? res[3] : -1, res ? res[4] : -1);
    }
}

/* ------------------------------------------------------------------ the computer players' chat (3.10) */
/* A line in the game's own chat, from a computer player: its name in its colour, as the game shows a player's
   message (the in-game chat handler EEMInGameChat 0x4b78c7 ends in the chat panel's add 0x661e91 with the
   player's colour at +0x438, its name at +0x24 and the text). Only on this PC: nothing is sent. */
typedef void (__attribute__((thiscall)) *ws_ctor_fn)(void *, const char *);
typedef void (__attribute__((thiscall)) *ws_dtor_fn)(void *);
typedef void (__attribute__((thiscall)) *chat_add_fn)(void *, void *, void *, void *, DWORD, DWORD);
static int chat_ok(void)
{
    static int ok = -1;
    if (ok >= 0) return ok;
    ok = 0;
    char ini[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Computer", "Chat", 1, ini)) return 0;
    static const BYTE head[8] = { 0x55, 0x8b, 0xec, 0x53, 0x56, 0x57, 0x6a, 0x3c };
    if (!rd((void *)0x661e91, 8) || memcmp((void *)0x661e91, head, 8) || !rd((void *)0x91977c, 4) || !rd((void *)0x917bb8, 4)) {
        ee_log("computer players: chat off (another game build)");
        return 0;
    }
    HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
    if (!lle || !GetProcAddress(lle, "??0UWideString@@QAE@PBD@Z") || !GetProcAddress(lle, "??1UWideString@@UAE@XZ")) return 0;
    ok = 1;
    return 1;
}
static void say(BYTE *pl, const char *text)
{
    if (!chat_ok() || !rd(pl + 0x438, 12) || !rd(pl + 0x24, 0x14)) return;
    void *ui = *(void **)0x91977c;
    BYTE *g = *(BYTE **)0x917bb8;
    if (!ui || !rd(g + 0x2cc, 4)) return;
    HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
    ws_ctor_fn ctor = (ws_ctor_fn)GetProcAddress(lle, "??0UWideString@@QAE@PBD@Z");
    ws_dtor_fn dtor = (ws_dtor_fn)GetProcAddress(lle, "??1UWideString@@UAE@XZ");
    __attribute__((aligned(8))) BYTE ws[64];
    memset(ws, 0, sizeof ws);
    ctor(ws, text);
    ((chat_add_fn)0x661e91)(ui, pl + 0x438, pl + 0x24, ws, *(DWORD *)(g + 0x2cc), 0);
    dtor(ws);
    ee_log("computer players: player %d says \"%s\"", *(int *)(pl + 0x45c), text);
}

static int stat(BYTE *pl, int k) { return rd(pl + 0x4a8 + 24 * k + 0x28, 4) ? *(int *)(pl + 0x4a8 + 24 * k + 0x28) : 0; }
static int is_cp(BYTE *pl)
{
    if (!rd(pl + 0xd58, 0xb0)) return 0;
    unsigned a = *(unsigned *)(pl + 0xd58), b = *(unsigned *)(pl + 0xd5c), r = *(unsigned *)(pl + 0xe04);
    return a && a < 1000 && b && b < 1000 && r && r < 10000;
}
static const char *pick(const char *const *l, int n) { return l[(GetTickCount() / 7 + (unsigned)rand()) % (unsigned)n]; }

static struct { int seen, age, capitol, blost, razed, out; double t_blost, t_line; } s_cp[9];
static void chat_events(double ms)
{
    static double last;
    if (ms < last - 1000.0) memset(s_cp, 0, sizeof s_cp);         /* a new match */
    if (ms - last < 2000.0 && ms >= last) return;
    last = ms;
    int me = *(int *)0x918e84;
    for (int p = 1; p < 9; p++) {
        BYTE *pl = rd((void *)(0x918374 + 4 * p), 4) ? *(BYTE **)(0x918374 + 4 * p) : NULL;
        if (!pl || p == me || !rd(pl, 0xb10) || !is_cp(pl)) continue;
        int age = stat(pl, 12), blost = stat(pl, 1), razed = stat(pl, 2), cap = 0, g = 0, units = 0;
        for (BYTE *e = *(BYTE **)(pl + 0x450); e && g < 20000; e = *(BYTE **)(e + 0x0c), g++) {
            if (!rd(e, 0x40)) break;
            BYTE *t = *(BYTE **)(e + 0x2c);
            if (!*(BYTE **)(e + 0x30) || !*(DWORD *)(e + 0x14) || !rd(t + 0x4b8, 4)) continue;
            units++;
            if (*(int *)(t + 0x4b8) == 41) cap++;
        }
        {   /* [Debug] CpChatTest=1: each computer player says a line at 20 s (tests) */
            static int t = -1;
            if (t < 0) { char ini[MAX_PATH]; snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir); t = GetPrivateProfileIntA("Debug", "CpChatTest", 0, ini); }
            static double tl;
            if (t == 1 && ms - tl > 30000.0 && s_cp[p].seen) { tl = ms; say(pl, "We have entered the Bronze Age. Our armies grow stronger."); }
        }
        if (!s_cp[p].seen) {
            s_cp[p].seen = 1; s_cp[p].age = age; s_cp[p].capitol = cap; s_cp[p].blost = blost; s_cp[p].razed = razed;
            s_cp[p].t_blost = ms; s_cp[p].t_line = ms;
            continue;
        }
        const char *line = NULL;
        char buf[160];
        int quiet = ms - s_cp[p].t_line < 45000.0;                    /* not more than one line in 45 s from a player */
        if (!s_cp[p].out && (units == 0 || pl[0x467])) {
            static const char *const L[] = { "Well played. This land is yours.", "We yield. You have won this war.",
                                             "Our people scatter... you are the stronger." };
            line = pick(L, 3); s_cp[p].out = 1;
        } else if (s_cp[p].out) continue;
        else if (age > s_cp[p].age && age > 0 && age < 16) {
            wchar_t an[64]; char a8[64];
            techtree_age_name(age, an, 64);
            WideCharToMultiByte(CP_ACP, 0, an, -1, a8, sizeof a8, NULL, NULL);
            static const char *const L[] = { "We have entered the %s. Our armies grow stronger.", "The %s has begun for us. Are you ready?",
                                             "%s! History is on our side." };
            snprintf(buf, sizeof buf, pick(L, 3), a8);
            line = buf;
        } else if (cap < s_cp[p].capitol) {
            static const char *const L[] = { "Our Capitol has fallen! You will pay for this.", "You burned our Capitol... we will rebuild, and return." };
            line = pick(L, 2);
        } else if (!quiet && blost - s_cp[p].blost >= 3 && ms - s_cp[p].t_blost < 90000.0) {
            static const char *const L[] = { "Enough! Our revenge will be swift.", "You dare to burn our town? Prepare yourself.",
                                             "Our buildings fall, but our will does not." };
            line = pick(L, 3);
        } else if (!quiet && razed - s_cp[p].razed >= 2) {
            static const char *const L[] = { "Another building falls before us.", "Your walls are no match for our army.",
                                             "Surrender now, while you still can." };
            line = pick(L, 3);
        }
        s_cp[p].age = age; s_cp[p].capitol = cap; s_cp[p].razed = razed;
        if (ms - s_cp[p].t_blost > 90000.0) { s_cp[p].blost = blost; s_cp[p].t_blost = ms; }
        if (line) {
            if (quiet && !strstr(line, "Age") && !s_cp[p].out && cap >= s_cp[p].capitol) continue;
            say(pl, line);
            s_cp[p].t_line = ms;
            s_cp[p].blost = blost; s_cp[p].t_blost = ms;
        }
    }
}

/* ------------------------------------------------------------------ allies (3.10) */
/* The game's computer player already answers an ally's flare: EEMSendFlare's handler (0x4bd6db) calls, for each of
   the sender's allies (the vector at player +0x884), player vtable +0x98 - EEComputerPlayer's (0x43d724) hands the
   place to its EECPCombatManager, which sends a group of its army there. Re-Vision adds, in single player:
   - when this player is attacked (matchinfo.c's attack alerts), the same flare at that place, as if he had sent
     it - so allied computer players come to defend him; one every 40 s at most;
   - a chat line from an ally when it answers a flare;
   - asking an ally for resources in the chat ("send wood", "need 300 gold"): it sends some if it can spare them. */
int mi_last_attack(float p[3], double *t);
double ee_now(void);
typedef void (__attribute__((thiscall)) *flare_ctor_fn)(void *, float *);
typedef void (__attribute__((thiscall)) *handler_fn)(void *);
typedef void (__attribute__((thiscall)) *sdtor_fn)(void *, int);
typedef void *(*new_fn)(size_t);
static handler_fn o_flare, o_chat;
static int s_hooks = -1;
static double s_said[9];                 /* game ms of each ally's last answer */

static BYTE *player(int p) { return p > 0 && p < 9 && rd((void *)(0x918374 + 4 * p), 4) ? *(BYTE **)(0x918374 + 4 * p) : NULL; }
static double game_ms(void) { BYTE *w = *(BYTE **)0x919774; return rd(w, 0x98) ? *(float *)(w + 0x94) : 0; }
static int single(void) { return net_role() == 0; }
/* this player's allies that are computer players */
static int allies(BYTE **out)
{
    int me = *(int *)0x918e84, n = 0;
    BYTE *mp = player(me);
    if (!mp || !rd(mp + 0x884, 12)) return 0;
    BYTE **b = *(BYTE ***)(mp + 0x888), **e = *(BYTE ***)(mp + 0x88c);
    if (!b || e < b || e - b > 16 || !rd(b, (size_t)(e - b) * 4)) return 0;
    static int logged;
    if (logged < 3) { logged++; ee_log("computer players: %d players in this player's alliance list", (int)(e - b)); }
    for (; b < e; b++) if (*b && *b != mp && rd(*b, 0xb10) && is_cp(*b) && !(*b)[0x467]) out[n++] = *b;
    return n;
}
static void ally_says(BYTE *pl, const char *const *lines, int n)
{
    int p = *(int *)(pl + 0x45c);
    double ms = game_ms();
    if (p < 1 || p > 8 || (s_said[p] && ms - s_said[p] < 30000.0 && ms >= s_said[p])) return;
    s_said[p] = ms;
    say(pl, pick(lines, n));
}

static void __attribute__((thiscall)) my_flare(void *msg)
{
    o_flare(msg);
    int me = *(int *)0x918e84;
    BYTE *mp = player(me), *al[16];
    if (!single() || !mp || ((BYTE *)msg)[0xa] != mp[0x464]) return;
    int n = allies(al);
    static const char *const L[] = { "We see your signal. Our troops are on their way!", "Help is coming - hold on!",
                                     "Understood. Sending soldiers to your flare." };
    for (int i = 0; i < n; i++) ally_says(al[i], L, 3);
}
/* a flare at p (tiles), from this player, through the game's own handler (only on this PC) */
static void send_flare(float x, float y)
{
    int me = *(int *)0x918e84;
    BYTE *mp = player(me);
    if (!mp || !o_flare) return;
    BYTE *msg = ((new_fn)0x683718)(0x18);
    if (!msg) return;
    float pos[2] = { x, y };
    ((flare_ctor_fn)0x659ca2)(msg, pos);
    msg[0xa] = mp[0x464];
    o_flare(msg);
    ((sdtor_fn)(*(void ***)msg)[0])(msg, 1);
}
static void defend_me(void)
{
    static double last_t, last_sent;
    float p[3];
    double t;
    int kind = mi_last_attack(p, &t);
    if (!kind || t == last_t) return;
    last_t = t;
    double now = ee_now();
    if (last_sent && now - last_sent < 40000.0) return;
    BYTE *al[16];
    int n = allies(al);
    if (!n) return;
    last_sent = now;
    /* the unit's place is x, y (the ground, in tiles) and z, the height - as the game's flare (0x66322b) */
    ee_log("computer players: this player is attacked at %.1f, %.1f (%.1f): %d allies called", p[0], p[1], p[2], n);
    send_flare(p[0], p[1]);
    static const char *const L[] = { "You are under attack! We are sending help.", "Hold on, friend - our army is coming!",
                                     "We will defend you. Troops are on the way." };
    for (int i = 0; i < n; i++) ally_says(al[i], L, 3);
}

/* the chat: a request for resources */
typedef const char *(__attribute__((thiscall)) *ws_cstr_fn)(void *);
static void resource_request(const char *text)
{
    static const char *const RN[5] = { "food", "wood", "stone", "gold", "iron" };
    char low[256];
    size_t n = 0;
    for (; text[n] && n < sizeof low - 1; n++) low[n] = (char)tolower((unsigned char)text[n]);
    low[n] = 0;
    int r = -1;
    for (int i = 0; i < 5; i++) if (strstr(low, RN[i])) { r = i; break; }
    if (r < 0 || !(strstr(low, "send") || strstr(low, "need") || strstr(low, "give") || strstr(low, "please") || strstr(low, "tribute")))
        return;
    int want = 0;
    for (const char *c = low; *c; c++) if (isdigit((unsigned char)*c)) { want = atoi(c); break; }
    if (want <= 0 || want > 2000) want = 300;
    BYTE *al[16];
    int na = allies(al);
    BYTE *best = NULL;
    for (int i = 0; i < na; i++)
        if (rd(al[i] + 0xaf8, 20) && (!best || ((int *)(al[i] + 0xaf8))[r] > ((int *)(best + 0xaf8))[r])) best = al[i];
    if (!best) return;
    int me = *(int *)0x918e84;
    BYTE *mp = player(me);
    if (!mp || !rd(mp + 0xaf8, 20)) return;
    int p = *(int *)(best + 0x45c);
    static double last[9][5];
    double ms = game_ms();
    char line[160];
    int have = ((int *)(best + 0xaf8))[r];
    int give = want < have / 3 ? want : have / 3;
    give -= give % 10;
    if (p >= 1 && p <= 8 && last[p][r] && ms - last[p][r] < 90000.0 && ms >= last[p][r]) {
        snprintf(line, sizeof line, "We just sent you %s. Ask again in a little while.", RN[r]);
    } else if (give < 50) {
        snprintf(line, sizeof line, "Sorry, we have little %s ourselves.", RN[r]);
    } else {
        ((int *)(best + 0xaf8))[r] -= give;
        ((int *)(mp + 0xaf8))[r] += give;
        if (p >= 1 && p <= 8) last[p][r] = ms;
        snprintf(line, sizeof line, "Here you go: %d %s.", give, RN[r]);
        ee_log("computer players: player %d sends %d %s", p, give, RN[r]);
    }
    say(best, line);
}
static void __attribute__((thiscall)) my_chat(void *msg)
{
    o_chat(msg);
    int me = *(int *)0x918e84;
    BYTE *mp = player(me);
    if (!single() || !mp || ((BYTE *)msg)[0xa] != mp[0x464]) return;
    HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
    ws_cstr_fn cstr = lle ? (ws_cstr_fn)GetProcAddress(lle, "??BUWideString@@QBEPBDXZ") : NULL;
    const char *t = cstr ? cstr((BYTE *)msg + 0x10) : NULL;
    if (t && rd(t, 1)) { ee_log("computer players: chat \"%.80s\"", t); resource_request(t); }
}
static int patch_slot(DWORD at, DWORD expect, void *repl, handler_fn *orig)
{
    DWORD old;
    if (!rd((void *)at, 4) || *(DWORD *)at != expect || !VirtualProtect((void *)at, 4, PAGE_READWRITE, &old)) return 0;
    *orig = *(handler_fn *)at;
    *(void **)at = repl;
    VirtualProtect((void *)at, 4, old, &old);
    return 1;
}
static void hooks(void)
{
    if (s_hooks >= 0) return;
    s_hooks = 0;
    char ini[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Computer", "Allies", 1, ini)) return;
    static const BYTE fl[3] = { 0x55, 0x8b, 0xec };
    if (!rd((void *)0x659ca2, 4) || *(BYTE *)0x659ca2 != 0x8b || !rd((void *)0x4bd6db, 3) || memcmp((void *)0x4bd6db, fl, 3)) {
        ee_log("computer players: allies off (another game build)");
        return;
    }
    s_hooks = patch_slot(0x82864c + 40, 0x4bd6db, (void *)my_flare, &o_flare) + 2 * patch_slot(0x82936c + 40, 0x4b78c7, (void *)my_chat, &o_chat);
    ee_log("computer players: allies %s (flare %d, chat %d)", s_hooks == 3 ? "on" : "partly on", s_hooks & 1, s_hooks >> 1);
}

/* every frame (modes_frame): once the match runs, the computer players have their copies */
void cp_frame(int in_match)
{
    static int frames;
    if (in_match) {
        watch();
        BYTE *w = *(BYTE **)0x919774;
        if (rd(w, 0x98)) chat_events(*(float *)(w + 0x94));
        hooks();
        if ((s_hooks & 1) && single()) defend_me();
    }
    if (!s_on) { frames = 0; return; }
    if (in_match && ++frames > 60) put_back();
}
