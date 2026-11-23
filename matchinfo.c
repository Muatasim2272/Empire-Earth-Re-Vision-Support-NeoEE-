/* matchinfo.c - Re-Vision 3.2: match information in the unit panel
 *
 * The empty left part of the unit panel shows the match time, four statistics of this player and
 * three game-speed buttons (Normal, 2x, 3x). It is drawn into the game's own picture right after
 * the panel's background, so the unit information, tooltips and the cursor stay on top of it.
 *
 * Everything comes from the game itself (GOG / Gold "Empire Earth.exe", 6,321,152 bytes; on any
 * other build this stays off):
 *   game time   world object (0x919774) +0x94, float, milliseconds - what the F11 clock shows
 *   game speed  float at 0x9183c0 - what the F11 clock shows next to the time
 *   statistics  EEPlayerStatistics at player +0x4a8, 31 series in the order of the Language.dll
 *               texts 31200 + n: 1 buildings lost, 2 razed, 3 units killed, 4 lost, 7-11 food, wood,
 *               gold, stone, iron gathered, 12 ages advanced, 13 army, 14 citizens, 20 hot keys.
 *               Each series is a vector of (value, time) pairs; most hold only the latest value.
 *   speed lock  byte at 0x918812 (multiplayer "Lock Speed")
 * A speed button sends the game's own speed message (EEMGameSpeed, the one Numpad +/- sends),
 * so the change goes the same way as the game's hotkeys, also in multiplayer.
 *
 * 3.6, idle citizens: the block shows how many of this player's citizens stand idle; a click selects the next
 * one, as the game's own Idle Citizen button / Tab does. Both come from the game's handler for that button
 * (EEUIEHKUnitSelection, 0x5d8bf0): it walks the player's unit list (player +0x450; node +0x0c next,
 * +0x14 live, +0x2c unit type, +0x30 unit, +0x3c count) and takes the citizens (type +0x4b4 = 6 or 0x16)
 * whose behaviour (unit +0x1e8) is in state 0x1388 (idle) or 0xfba. The click calls that handler with
 * its "idle citizen" flag, on the game's thread, like the speed buttons send their message.
 *
 * 3.4, multiplayer: only the host sets the game speed (net.c tells who hosts).
 *   - The host's buttons always work, also when the host locked the speed in the game setup.
 *   - On the other players' PCs with Re-Vision the buttons are greyed out and the game's own speed
 *     hotkeys are held back (the lock byte is set on that PC only; the game reads it nowhere else).
 *   - Players without Re-Vision can still press the game's hotkeys. The host's Re-Vision then sets
 *     the host's speed again at once (a new speed message, so every PC stays in step); a speed the
 *     host chose with the buttons or the hotkeys is kept. The host's hotkeys are recognised by a
 *     counter at the start of the game's speed-hotkey function (0x64a2a3).
 *   - The speed message carries the speed as a plain float and the receiving side copies it as it
 *     is (EEMGameSpeed handler 0x4b6bd4), so 3x works on PCs without Re-Vision too.
 */
#include "d3d11_backend.h"
#include <stdlib.h>

#define EE_WORLD      0x919774
#define EE_SPEED      0x9183c0
#define EE_PLAYERS    0x918374
#define EE_ME         0x918e84
#define EE_LOCK       0x918812
#define EE_DISPATCH   0x91984c
#define EE_NEW        0x683718     /* operator new (cdecl) */
#define EE_SPEED_MSG  0x64a631     /* EEMGameSpeed::EEMGameSpeed(float) */
#define EE_STATS_OFS  0x4a8

enum { ST_BLD_LOST = 1, ST_BLD_RAZED = 2, ST_KILLED = 3, ST_LOST = 4, ST_HOTKEYS = 20 };   /* index = the Language.dll text 31200 + index (3.5: was one off) */
static const float speeds[3] = { 1.0f, 2.0f, 3.0f };

static int s_ok = -1;
static int check_build(void)
{
    if (s_ok >= 0) return s_ok;
    BYTE *base = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    s_ok = nt->OptionalHeader.ImageBase == 0x400000 && nt->OptionalHeader.SizeOfImage >= 0x682000 &&
           *(WORD *)0x5463e3 == 0x05d9 && *(DWORD *)0x5463e5 == EE_SPEED &&          /* F11 clock: fld [speed] */
           *(DWORD *)0x64a655 == 0x8d9c00c7 &&                                      /* EEMGameSpeed ctor: mov [eax], vtable */
           *(WORD *)0x64a2a9 == 0x3d80 && *(DWORD *)0x64a2ab == EE_LOCK;            /* speed hotkey: cmp byte [lock], 0 */
    char ini[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    if (!GetPrivateProfileIntA("Renderer", "MatchInfo", 1, ini)) s_ok = 0;
    ee_log("match info: %s", s_ok ? "on" : "off (MatchInfo=0 or another game build)");
    return s_ok;
}

static int readable(const void *p, size_t n)
{
    MEMORY_BASIC_INFORMATION mi;
    if (!p || !VirtualQuery(p, &mi, sizeof mi)) return 0;
    if (mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    return (const BYTE *)p + n <= (const BYTE *)mi.BaseAddress + mi.RegionSize;
}

static int stat_of(BYTE *st, int k)
{
    BYTE *e = st + (3 * k + 3) * 8;
    if (!readable(e, 12)) return 0;
    BYTE *b = *(BYTE **)(e + 4), *en = *(BYTE **)(e + 8);
    if (!b || en <= b || !readable(en - 8, 8)) return 0;
    return *(int *)(en - 8);
}

/* ------------------------------------------------------------------ idle citizens (3.6) */
#define EE_IDLE_FN    0x5d8bf0     /* EEUIEHKUnitSelection::Execute: select idle citizens / military / a unit type */
#define EE_IDLE_VT    0x834870     /* its vtable */
static int idle_build_ok(void)
{
    static int ok = -1;
    if (ok < 0) {
        static const BYTE pro[] = { 0x55, 0x8b, 0xec, 0x83, 0xec, 0x68 };                  /* push ebp / mov ebp, esp / sub esp, 68h */
        ok = !memcmp((void *)EE_IDLE_FN, pro, sizeof pro) &&
             *(DWORD *)0x5d8c55 == 0x0450b78b &&                                         /* mov esi, [edi+450h] */
             *(DWORD *)0x5d8cc9 == 0x88f07d81 && *(DWORD *)(EE_IDLE_VT + 4) == EE_IDLE_FN;   /* cmp [ebp-10h], 1388h; vtable slot 1 */
        ee_log("match info: idle citizens %s", ok ? "on" : "off (another game build)");
    }
    return ok;
}
static int idle_citizens(BYTE *pl)
{
    if (!idle_build_ok() || !readable(pl + 0x450, 4)) return 0;
    int n = 0, guard = 0;
    for (BYTE *e = *(BYTE **)(pl + 0x450); e && guard < 20000; e = *(BYTE **)(e + 0x0c), guard++) {
        if (!readable(e, 0x40)) break;
        BYTE *u = *(BYTE **)(e + 0x30), *t = *(BYTE **)(e + 0x2c);
        if (!u || *(int *)(e + 0x3c) <= 0 || !*(DWORD *)(e + 0x14) || !readable(t + 0x4b4, 4)) continue;
        int fam = *(int *)(t + 0x4b4);
        if (fam != 6 && fam != 0x16) continue;
        BYTE *bh = readable(u + 0x1e8, 4) ? *(BYTE **)(u + 0x1e8) : NULL;
        int state = bh && readable(bh + 0x24, 4) ? *(int *)(bh + 0x24) : 0;
        if (state == 0x1388 || state == 0xfba) n++;
    }
    return n;
}
static void select_next_idle(void)          /* on the game's thread (Flip) */
{
    if (!idle_build_ok()) return;
    struct { void *vt; DWORD pad[2]; int type; BYTE citizen, military, pad2[2]; DWORD more[8]; } ev;
    memset(&ev, 0, sizeof ev);
    ev.vt = (void *)EE_IDLE_VT;
    ev.type = -1;
    ev.citizen = 1;
    typedef int (__attribute__((thiscall)) *exec_fn)(void *, DWORD, DWORD);
    int me = *(int *)EE_ME;
    BYTE *pl = me >= 0 && me < 16 ? *(BYTE **)(EE_PLAYERS + 4 * me) : NULL;
    int hk0 = pl ? stat_of(pl + EE_STATS_OFS, ST_HOTKEYS) : -1;
    ((exec_fn)EE_IDLE_FN)(&ev, 0, 0);
    ee_log("match info: next idle citizen (%d idle, hot keys %d -> %d)", pl ? idle_citizens(pl) : -1, hk0, pl ? stat_of(pl + EE_STATS_OFS, ST_HOTKEYS) : -1);
}

/* ------------------------------------------------------------------ the next age (3.7) */
/* The reminder needs this player's food, gold and iron and the current age. Both come from what the game
   itself shows: the age from the top bar (post.c, g_epoch 1..14) and the stock from the resource counters
   in the HUD, which the game writes as text (text.c passes every short text in the lower half here). The
   counters are the five plain numbers on the line of the population counter ("12/50"): food, wood, stone,
   gold, iron from left to right. The age costs are the game's (dbtechtree.dat, "Epoch ..." techs):
   the same for every civilization. While the age is being researched the reminder stays quiet: the game
   takes the whole price at once, so a drop of food, gold and iron by about the price marks the start, and
   a rise by about the price a cancel. */
static const int age_cost[15][3] = {                        /* food, gold, iron to reach age i (1..14) */
    { 0, 0, 0 }, { 0, 0, 0 }, { 850, 0, 0 }, { 750, 400, 400 }, { 1000, 500, 500 }, { 1200, 625, 625 }, { 1450, 725, 725 },
    { 1650, 825, 825 }, { 1750, 850, 850 }, { 1800, 900, 900 }, { 2200, 1100, 1100 }, { 2250, 1150, 1150 },
    { 2350, 1175, 1175 }, { 2675, 1350, 1350 }, { 2700, 1375, 1375 } };
static struct { int x, y, v; } s_nums[16];              /* this frame's numbers in the lower half */
static int s_nnum, s_pop_y = -1000, s_pop_x;
static int s_res[5] = { -1, -1, -1, -1, -1 };           /* food, wood, stone, gold, iron as the HUD shows them */
static double s_res_t;
static int s_res_x[5], s_res_y = -1000;                 /* 3.9.9: where the numbers are (game pixels) */
void mi_note_number(const char *str, int x, int y)
{
    const char *sl = strchr(str, '/');
    int digits = 0, other = 0;
    for (const char *c = str; *c; c++) { if (*c >= '0' && *c <= '9') digits++; else if (*c != '/' && *c != ' ') other++; }
    if (!digits || other) return;
    if (sl) { s_pop_y = y; s_pop_x = x; return; }       /* the population counter: its line holds the stock */
    if (s_nnum < 16) { s_nums[s_nnum].x = x; s_nums[s_nnum].y = y; s_nums[s_nnum].v = atoi(str); s_nnum++; }
}
static void stock_frame(void)                           /* once a frame: this frame's numbers -> the stock */
{
    int k = 0, xs[5], vs[5];
    for (int i = 0; i < s_nnum && k < 5; i++)
        if (abs(s_nums[i].y - s_pop_y) <= 6 && s_nums[i].x < s_pop_x) { xs[k] = s_nums[i].x; vs[k] = s_nums[i].v; k++; }
    if (k == 5) {
        for (int i = 0; i < 5; i++)                     /* left to right */
            for (int j = i + 1; j < 5; j++)
                if (xs[j] < xs[i]) { int t = xs[i]; xs[i] = xs[j]; xs[j] = t; t = vs[i]; vs[i] = vs[j]; vs[j] = t; }
        memcpy(s_res, vs, sizeof s_res);
        memcpy(s_res_x, xs, sizeof s_res_x);
        s_res_y = s_pop_y;
        s_res_t = ee_now();
        static int said;
        if (!said++) ee_log("match info: stock from the HUD: food %d, wood %d, stone %d, gold %d, iron %d", vs[0], vs[1], vs[2], vs[3], vs[4]);
    }
    s_nnum = 0;
}

static int cfg_age_reminder(void)                      /* [Renderer] AgeReminder=0 turns the notices off */
{
    static int v = -1;
    if (v < 0) {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        v = GetPrivateProfileIntA("Renderer", "AgeReminder", 1, ini) != 0;
    }
    return v;
}
static int topbar_on(void);                                 /* 3.9.6, at the end */
void techtree_age_name(int e, wchar_t *out, int n);         /* techtree.c */
typedef struct { int next; int ready; int busy; int miss[3]; int need[5], miss5[5], live, pct, left_ms; } AgeState;
static AgeState s_age;
/* 3.9.9: the price the game itself asks for a technology (the next age), with the game variant's and the
   civilization's changes (NeoEE's too): the player's tech tree (player +0x9d4) gives the node (0x4019a1), the
   node's own cost (vtable +0xc: resource, a building key, a factor; what 0x556faa compares with the stock at
   player +0xaf8) and the player's cost change (player vtable +0x6c). Resources 2..6. 0 = not readable. */
static int tech_node_ok(void)
{
    static int ok = -1;
    if (ok < 0) ok = *(const BYTE *)0x4019a1 == 0x56 && *(const DWORD *)0x556fbe == 0x0af8be8d && *(const BYTE *)0x556fe0 == 0xff &&
                     *(const DWORD *)0x5be8b4 == 0x83ec8b55;
    return ok;
}
static BYTE *tech_node(BYTE *pl, int id)
{
    if (!tech_node_ok() || !readable(pl + 0x9d4, 4)) return NULL;
    void *tree = *(void **)(pl + 0x9d4);
    if (!readable(tree, 16)) return NULL;
    typedef BYTE *(__attribute__((thiscall)) *find_fn)(void *, int);
    BYTE *n = ((find_fn)0x4019a1)(tree, id);
    return readable(n, 0x20) && readable(*(void **)n, 0x10) ? n : NULL;
}
static int tech_price(BYTE *pl, int id, int out[7])
{
    BYTE *n = tech_node(pl, id);
    if (!n) return 0;
    typedef int (__attribute__((thiscall)) *cost_fn)(void *, int, int, float);
    typedef int (__attribute__((thiscall)) *mod_fn)(void *, int);
    cost_fn cf = (cost_fn)(*(void ***)n)[3];
    mod_fn mf = (mod_fn)(*(void ***)pl)[0x6c / 4];
    for (int r = 2; r < 7; r++) {
        int c = cf(n, r, -1, 1.0f);
        out[r] = mf(pl, (int)(c * 1.0f + 0.5f));
    }
    return 1;
}
/* 3.9.9: the research of the next age: the node lists the building researching it (+0x34..+0x38); that Town
   Center (object 35) or Capitol (41) counts the time left down at +0x27c (game ms). The full time is the longest
   seen for this research, and at least the age's own research time (dbtechtree: 120 s + 5 s per age). */
static int research_left(BYTE *pl, int id, double *total_ms)
{
    BYTE *n = tech_node(pl, id);
    if (!n || !readable(n + 0x34, 8)) return -1;
    BYTE **b = *(BYTE ***)(n + 0x34), **be = *(BYTE ***)(n + 0x38);
    if (!b || be <= b) return 0;                         /* not being researched */
    int best = 0, guard = 0;
    for (BYTE *en = *(BYTE **)(pl + 0x450); en && guard < 20000; en = *(BYTE **)(en + 0x0c), guard++) {
        if (!readable(en, 0x40)) break;
        BYTE *u = *(BYTE **)(en + 0x30), *ty = *(BYTE **)(en + 0x2c);
        if (!u || !readable(ty + 0x4b8, 4) || !readable(u + 0x27c, 4)) continue;
        int oid = *(int *)(ty + 0x4b8), left = *(int *)(u + 0x27c);
        if ((oid == 35 || oid == 41) && left > best && left < 2000000) best = left;
    }
    double base = 120000.0 + 5000.0 * id;
    if (*total_ms < base) *total_ms = base;
    if (best > *total_ms) *total_ms = best;
    return best > 0 ? best : 1;
}
static void age_update(double game_ms)
{
    static int last_epoch, prev[5] = { -1, -1, -1, -1, -1 }, reminders;
    static double busy_until, last_toast, total_ms;
    double now = ee_now();
    int e = g_epoch;
    memset(&s_age, 0, sizeof s_age);
    if (e < 1 || e >= 14 || now - s_res_t > 5000.0 || s_res[0] < 0) { last_epoch = e; return; }
    if (e != last_epoch) { last_epoch = e; busy_until = 0; reminders = 0; total_ms = 0; }
    int me = *(int *)EE_ME;
    BYTE *pl = me >= 0 && me < 16 && readable((void *)(EE_PLAYERS + 4 * me), 4) ? *(BYTE **)(EE_PLAYERS + 4 * me) : NULL;
    if (pl && !readable(pl, 0xb10)) pl = NULL;
    /* the price: the game's own (the node of the next age is the tech with this age's number); else the table */
    int pr[7] = { 0 }, live = pl && tech_price(pl, e, pr);
    const int *c = age_cost[e + 1];
    int need[5];
    if (live) for (int r = 0; r < 5; r++) need[r] = pr[r + 2] > 0 ? pr[r + 2] : 0;
    else { need[0] = c[0]; need[1] = 0; need[2] = 0; need[3] = c[1]; need[4] = c[2]; }
    /* researching: the game's own (the node), else the price taken at once / given back */
    int left = live ? research_left(pl, e, &total_ms) : -1;
    if (left < 0) {
        if (prev[0] >= 0) {
            int df = prev[0] - s_res[0], dg = prev[3] - s_res[3], di = prev[4] - s_res[4];
            int took = df >= c[0] - 80 && df <= c[0] + 5 && (!c[1] || (dg >= c[1] - 80 && dg <= c[1] + 5)) && (!c[2] || (di >= c[2] - 80 && di <= c[2] + 5));
            int back = -df >= c[0] - 5 && -df <= c[0] + 80 && (!c[1] || (-dg >= c[1] - 5 && -dg <= c[1] + 80));
            if (took) busy_until = game_ms + 200000.0 * 3;
            if (back) busy_until = 0;
        }
        s_age.busy = game_ms < busy_until;
        s_age.pct = -1;
    } else {
        s_age.busy = left > 0;
        if (!s_age.busy) total_ms = 0;
        s_age.pct = s_age.busy && total_ms > 0 ? (int)(100.0 * (1.0 - left / total_ms) + 0.5) : -1;
        if (s_age.pct > 99) s_age.pct = 99;
        s_age.left_ms = left;
    }
    memcpy(prev, s_res, sizeof prev);
    s_age.next = e + 1;
    s_age.live = live;
    int ok = 1;
    for (int r = 0; r < 5; r++) {
        s_age.need[r] = need[r];
        s_age.miss5[r] = need[r] > s_res[r] ? need[r] - s_res[r] : 0;
        if (s_age.miss5[r]) ok = 0;
    }
    s_age.miss[0] = s_age.miss5[0]; s_age.miss[1] = s_age.miss5[3]; s_age.miss[2] = s_age.miss5[4];
    s_age.ready = !s_age.busy && ok;
    /* the gentle part: a notice when it becomes possible, once more two minutes later if still not started */
    if (s_age.busy) reminders = 2;
    if (s_age.ready && cfg_age_reminder() && (reminders == 0 || (reminders == 1 && now - last_toast > 120000.0))) {
        wchar_t l1[96], an[64];
        techtree_age_name(e + 1, an, 64);
        _snwprintf(l1, 96, L"You can advance to the %ls", an);
        toast_show(l1, L"Research it at your Town Center or Capitol", 6000);
        last_toast = now;
        reminders++;
    }
}

/* ------------------------------------------------------------------ the army overview (3.8) */
/* A small plate under the top bar, on the right: this player's army by group (infantry, archers, cavalry, siege, tanks,
   mechs, aircraft, ships, heroes and priests), counted four times a second from the same unit list as the
   idle citizens (the unit type's object ID at +0x4b8 -> army.h). [Renderer] ArmyOverview=0 turns it off. */
#include "army.h"
static int s_in_match;
static int s_army[11], s_army_total;
static int army_on(void)
{
    static int v = -1;
    if (v < 0) {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        v = GetPrivateProfileIntA("Renderer", "ArmyOverview", 1, ini) != 0;
    }
    return v;
}
static void attack_scan(BYTE *pl, double game_ms);      /* 3.9, below */
static int alerts_on(void);
static void army_count(void)
{
    static double last;
    double now = ee_now();
    if (now - last < 250.0 || (!army_on() && !alerts_on()) || !idle_build_ok()) return;
    last = now;
    static int dbg = -1;                                   /* [Debug] ArmyPlayer=n: count player n (tests) */
    if (dbg < 0) { char ini[MAX_PATH]; snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir); dbg = GetPrivateProfileIntA("Debug", "ArmyPlayer", 0, ini); }
    int me = dbg > 0 && dbg < 9 ? dbg : *(int *)EE_ME, n[11] = { 0 }, tot = 0, guard = 0;
    BYTE *pl = me >= 0 && me < 16 && readable((void *)(EE_PLAYERS + 4 * me), 4) ? *(BYTE **)(EE_PLAYERS + 4 * me) : NULL;
    if (pl && readable(pl + 0x450, 4))
        for (BYTE *e = *(BYTE **)(pl + 0x450); e && guard < 20000; e = *(BYTE **)(e + 0x0c), guard++) {
            if (!readable(e, 0x40)) break;
            BYTE *t = *(BYTE **)(e + 0x2c);
            if (!*(BYTE **)(e + 0x30) || *(int *)(e + 0x3c) <= 0 || !*(DWORD *)(e + 0x14) || !readable(t + 0x4b8, 4)) continue;
            int id = *(int *)(t + 0x4b8);
            int c = id >= 0 && id <= ARMY_MAXID ? army_cat[id] : 0;
            if (c > 0 && c < 11) { n[c]++; tot++; }
        }
    memcpy(s_army, n, sizeof n);
    s_army_total = tot;
    if (pl && dbg <= 0) {                                  /* 3.9: attack alerts (this player only) */
        BYTE *w = *(BYTE **)EE_WORLD;
        attack_scan(pl, readable(w, 0xd4) ? *(float *)(w + 0x94) : 0);
    }
    static int said;
    if (!said++) ee_log("army overview: on (player %d, %d units in the army)", me, tot);
}
/* ------------------------------------------------------------------ attack alerts (3.9) */
/* The same walk over this player's units remembers each one's hit points (list node +0x3c, what the unit
   panel shows as "now/max", see 0x656017). Hit points that drop mean an attack: a notice says what is being
   attacked (buildings first, then citizens, then the army) and a plate under the army overview offers to
   look - a click on it, or the Home key, moves the camera there the way the game's own Idle Citizen button
   does (0x918cd0: 0x51ee1d, then 0x51ec85 with the unit's position at unit +0x13c / +0x14c / +0x15c).
   One notice per place every 20 seconds. [Renderer] AttackAlerts=0 turns it off. */
#define HPN 4096
static struct { BYTE *node; int hp; unsigned gen; } s_hp[HPN];
static unsigned s_hp_gen;
static struct { int kind; float pos[3]; double t; double shown; } s_alert;     /* kind 1 building, 2 citizen, 3 army */
static volatile LONG s_want_jump;
static int alerts_on(void)
{
    static int v = -1;
    if (v < 0) {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        v = GetPrivateProfileIntA("Renderer", "AttackAlerts", 1, ini) != 0;
    }
    return v;
}
static int hp_seen(BYTE *node, int hp)                     /* the hit points it had last time (-1: new) */
{
    unsigned h = ((unsigned)(UINT_PTR)node >> 4) * 2654435761u % HPN;
    for (int i = 0; i < HPN; i++) {
        unsigned k = (h + i) % HPN;
        if (s_hp[k].node == node) { int old = s_hp[k].hp; s_hp[k].hp = hp; s_hp[k].gen = s_hp_gen; return old; }
        if (!s_hp[k].node || s_hp[k].gen + 8 < s_hp_gen) { s_hp[k].node = node; s_hp[k].hp = hp; s_hp[k].gen = s_hp_gen; return -1; }
    }
    return -1;
}
static void attack_seen(int kind, BYTE *u)
{
    double now = ee_now();
    float p[3] = { *(float *)(u + 0x13c), *(float *)(u + 0x14c), *(float *)(u + 0x15c) };
    float dx = p[0] - s_alert.pos[0], dz = p[2] - s_alert.pos[2];
    int close_by = dx * dx + dz * dz < 40.0f * 40.0f;
    if (s_alert.t && now - s_alert.t < 20000.0 && close_by) {      /* the same fight: keep the place fresh */
        s_alert.t = now;
        if (kind < s_alert.kind) s_alert.kind = kind;
        return;
    }
    if (s_alert.shown && now - s_alert.shown < 20000.0 && kind >= s_alert.kind) return;
    s_alert.kind = kind;
    memcpy(s_alert.pos, p, sizeof p);
    s_alert.t = s_alert.shown = now;
    static const wchar_t *what[4] = { L"", L"Your buildings are under attack!", L"Your citizens are under attack!", L"Your army is under attack!" };
    ee_log("attack alerts: %s at %.0f, %.0f", kind == 1 ? "buildings" : kind == 2 ? "citizens" : "army", p[0], p[2]);
    toast_show(what[kind], L"Click the alert under the army overview, or press Home, to look", 5000);
}
static void attack_scan(BYTE *pl, double game_ms)
{
    static double start_ms = -1;
    s_hp_gen++;
    if (!alerts_on()) return;
    static double last_ms = -1;
    if (start_ms < 0 || game_ms < last_ms || game_ms - last_ms > 10000.0) start_ms = game_ms;   /* new or loaded game */
    last_ms = game_ms;
    int watch = game_ms - start_ms > 3000.0;               /* the first moments of a (loaded) game: just learn */
    int guard = 0;
    for (BYTE *e = *(BYTE **)(pl + 0x450); e && guard < 20000; e = *(BYTE **)(e + 0x0c), guard++) {
        if (!readable(e, 0x40)) break;
        BYTE *u = *(BYTE **)(e + 0x30), *t = *(BYTE **)(e + 0x2c);
        if (!u || !*(DWORD *)(e + 0x14) || !readable(t + 0x4b8, 4) || !readable(u + 0x160, 4)) continue;
        int hp = *(int *)(e + 0x3c), old = hp_seen(e, hp);
        static int test = -1;                              /* [Debug] AlertTest=1: one made-up hit (tests) */
        if (test < 0) { char ini[MAX_PATH]; snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir); test = GetPrivateProfileIntA("Debug", "AlertTest", 0, ini); }
        static double test_t;
        if (test == 1 && watch && old > 1 && *(int *)(t + 0x4b4) == 2 && ee_now() - test_t > 25000.0) { test_t = ee_now(); old = hp + 1; ee_log("attack alerts: test hit"); }
        if (!watch || old < 0 || hp >= old) continue;
        int ut = *(int *)(t + 0x4b4), id = *(int *)(t + 0x4b8);
        int kind = ut == 2 || ut == 25 || ut == 29 ? 1 : (ut == 6 || ut == 22) ? 2 : (id >= 0 && id <= ARMY_MAXID && army_cat[id]) ? 3 : 0;
        if (kind) attack_seen(kind, u);
    }
}
static void jump_to_attack(void)                           /* on the game's thread (Flip) */
{
    if (!s_alert.t || !idle_build_ok()) return;
    static int ok = -1;
    if (ok < 0) {
        ok = *(BYTE *)0x51ee1d != 0 && *(BYTE *)0x51ec85 != 0 && *(BYTE *)0x5d900f == 0xbe && *(DWORD *)0x5d9010 == 0x918cd0;   /* mov esi, camera */
        if (!ok) ee_log("attack alerts: the camera move is not in this game build");
    }
    if (!ok) return;
    typedef void (__attribute__((thiscall)) *prep_fn)(void *);
    typedef void (__attribute__((thiscall)) *move_fn)(void *, float *, int, int);
    typedef void (__attribute__((thiscall)) *upd_fn)(void *);
    float p[3];
    memcpy(p, s_alert.pos, sizeof p);
    ((prep_fn)0x51ee1d)((void *)0x918cd0);
    ((move_fn)0x51ec85)((void *)0x918cd0, p, 0, 1);
    void *ui = *(void **)0x9428a8;
    if (ui) ((upd_fn)0x515611)(ui);
    ee_log("attack alerts: camera moved to %.0f, %.0f", p[0], p[2]);
}
/* computer.c (3.10): the last attack on this player: its place, when (ee_now ms) and what (1 buildings, 2 citizens, 3 army) */
int mi_last_attack(float p[3], double *t) { if (!s_alert.t) return 0; memcpy(p, s_alert.pos, sizeof s_alert.pos); *t = s_alert.shown; return s_alert.kind; }
int mi_alert_key(void) { if (!s_alert.t || ee_now() - s_alert.t > 30000.0) return 0; InterlockedExchange(&s_want_jump, 1); return 1; }

static RECT s_alert_rect;                                  /* the plate on the window */
static ID3D11Texture2D *s_ltex;
static ID3D11ShaderResourceView *s_lsrv;
static int s_ltw, s_lth;
static unsigned s_lhash;

static ID3D11Texture2D *s_atex;
static ID3D11ShaderResourceView *s_asrv;
static int s_atw, s_ath;
static unsigned s_ahash;
void mi_army_release(void)
{
    SAFE_RELEASE(s_asrv); SAFE_RELEASE(s_atex); s_atw = s_ath = 0; s_ahash = 0;
    SAFE_RELEASE(s_lsrv); SAFE_RELEASE(s_ltex); s_ltw = s_lth = 0; s_lhash = 0;
}
/* 3.9: the attack alert plate, under the army overview, for 12 seconds after the last hit */
static void plate_text(const wchar_t *line, int head_chars, DWORD edge_rgb, float k, ID3D11Texture2D **tex, ID3D11ShaderResourceView **srv,
                       int *ptw, int *pth)
{
    HDC dc = CreateCompatibleDC(NULL);
    HFONT f = CreateFontW(-(int)(21 * k), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HGDIOBJ of = SelectObject(dc, f);
    SIZE sz = { 0, 0 }, hs = { 0, 0 };
    GetTextExtentPoint32W(dc, line, (int)wcslen(line), &sz);
    GetTextExtentPoint32W(dc, line, head_chars, &hs);
    int tw = (sz.cx + (int)(30 * k)) & ~1, th = (int)(36 * k), e = k >= 0.75f ? 2 : 1;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = tw; bi.bmiHeader.biHeight = -th;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (bm) {
        HGDIOBJ ob = SelectObject(dc, bm);
        memset(bits, 0, (size_t)tw * th * 4);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        RECT r = { (LONG)(15 * k), 0, tw, th };
        DrawTextW(dc, line, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        GdiFlush();
        DWORD *px = bits;
        int head_end = (int)(15 * k) + hs.cx;
        int er = edge_rgb >> 16 & 255, eg = edge_rgb >> 8 & 255, eb = edge_rgb & 255;
        for (int y = 0; y < th; y++)
            for (int x = 0; x < tw; x++) {
                DWORD c = px[y * tw + x];
                int a = (int)((c >> 16 & 255) * 30 + (c >> 8 & 255) * 59 + (c & 255) * 11) / 100;
                int edge = x < e || y < e || x >= tw - e || y >= th - e;
                int br = edge ? er : 10, bg = edge ? eg : 20, bb = edge ? eb : 36, ba = edge ? 230 : 184;
                int tr = x <= head_end ? er : 0xd8, tg = x <= head_end ? eg : 0xe2, tb = x <= head_end ? eb : 0xee;
                int R = br + (tr - br) * a / 255, Gc = bg + (tg - bg) * a / 255, B = bb + (tb - bb) * a / 255, A = ba + (255 - ba) * a / 255;
                px[y * tw + x] = (DWORD)A << 24 | (DWORD)R << 16 | (DWORD)Gc << 8 | (DWORD)B;
            }
        if (!*tex || *ptw != tw || *pth != th) {
            SAFE_RELEASE(*srv); SAFE_RELEASE(*tex);
            D3D11_TEXTURE2D_DESC td = { (UINT)tw, (UINT)th, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                        D3D11_BIND_SHADER_RESOURCE, 0, 0 };
            if (SUCCEEDED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, tex)))
                ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)*tex, NULL, srv);
            *ptw = tw; *pth = th;
        }
        if (*tex) ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)*tex, 0, NULL, bits, (UINT)tw * 4, 0);
        SelectObject(dc, ob); DeleteObject(bm);
    }
    SelectObject(dc, of); DeleteObject(f); DeleteDC(dc);
}
void mi_alert_draw(int W, int H)
{
    s_alert_rect.right = 0;
    if (!s_in_match || !alerts_on() || !s_alert.t || ee_now() - s_alert.t > 12000.0 || ee_now() - s_res_t > 2000.0) return;
    static const wchar_t *what[4] = { L"", L"BUILDINGS UNDER ATTACK", L"CITIZENS UNDER ATTACK", L"ARMY UNDER ATTACK" };
    wchar_t line[96];
    _snwprintf(line, 96, L"%s      click or Home: look", what[s_alert.kind]);
    float k = H / 1440.0f;
    if (k < 0.5f) k = 0.5f;
    unsigned h = (unsigned)s_alert.kind * 7919u + (unsigned)(k * 1000);
    if (!s_ltex || h != s_lhash) { plate_text(line, (int)wcslen(what[s_alert.kind]), 0xf0574e, k, &s_ltex, &s_lsrv, &s_ltw, &s_lth); s_lhash = h; }
    if (!s_lsrv) return;
    int x0 = W - s_ltw - (int)(14 * k), y0 = (int)((army_on() ? 96 : 52) * k);
    SetRect(&s_alert_rect, x0, y0, x0 + s_ltw, y0 + s_lth);
    quad_draw(s_lsrv, &s_alert_rect, NULL, s_ltw, s_lth, 4, W, H, NULL);
}
/* panel.c: a click at the game's cursor (game pixels): 1 = it was on the alert plate */
int mi_alert_click(int gx, int gy)
{
    extern RECT g_game_dst;
    if (s_alert_rect.right <= s_alert_rect.left || !G.rt_w || g_game_dst.right <= g_game_dst.left) return 0;
    float wx = g_game_dst.left + gx * (float)(g_game_dst.right - g_game_dst.left) / G.rt_w;
    float wy = g_game_dst.top + gy * (float)(g_game_dst.bottom - g_game_dst.top) / G.rt_h;
    if (wx < s_alert_rect.left || wx >= s_alert_rect.right || wy < s_alert_rect.top || wy >= s_alert_rect.bottom) return 0;
    InterlockedExchange(&s_want_jump, 1);
    return 1;
}
/* dd_main.c, on the window's picture after the frame rate (y0: below it when that is shown) */
void mi_army_draw(int W, int H, int below_fps)
{
    if (!s_in_match || !army_on() || !check_build() || !idle_build_ok()) return;
    if (ee_now() - s_res_t > 2000.0) return;               /* only with the game's HUD (its resource counters) on screen */
    static const wchar_t *gname[11] = { L"", L"Infantry", L"Archers", L"Cavalry", L"Siege", L"Tanks", L"Mechs", L"Aircraft", L"Ships", L"", L"Heroes" };
    wchar_t line[200];
    _snwprintf(line, 200, L"ARMY  %d", s_army_total);
    int any = 0;
    for (int c = 1; c < 11; c++)
        if (s_army[c]) { _snwprintf(line + wcslen(line), 200 - wcslen(line), L"%s%s %d", any ? L"   \x00b7   " : L"      ", gname[c], s_army[c]); any = 1; }
    float k = H / 1440.0f;
    if (k < 0.5f) k = 0.5f;
    unsigned h = 2166136261u;
    for (const wchar_t *c = line; *c; c++) h = (h ^ *c) * 16777619u;
    h = (h ^ (unsigned)(k * 1000)) * 16777619u;
    if (!s_atex || h != s_ahash) {
        HDC dc = CreateCompatibleDC(NULL);
        HFONT f = CreateFontW(-(int)(21 * k), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
        HGDIOBJ of = SelectObject(dc, f);
        SIZE sz = { 0, 0 };
        GetTextExtentPoint32W(dc, line, (int)wcslen(line), &sz);
        int tw = (sz.cx + (int)(30 * k)) & ~1, th = (int)(36 * k), e = k >= 0.75f ? 2 : 1;
        BITMAPINFO bi;
        memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = tw; bi.bmiHeader.biHeight = -th;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        void *bits = NULL;
        HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
        if (bm) {
            HGDIOBJ ob = SelectObject(dc, bm);
            memset(bits, 0, (size_t)tw * th * 4);
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, RGB(255, 255, 255));
            RECT r = { (LONG)(15 * k), 0, tw, th };
            DrawTextW(dc, line, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            GdiFlush();
            DWORD *px = bits;
            int head_end = (int)(15 * k);
            {   /* "ARMY  n" in cyan, the groups in light grey-blue */
                SIZE hs; wchar_t hd[24];
                _snwprintf(hd, 24, L"ARMY  %d", s_army_total);
                GetTextExtentPoint32W(dc, hd, (int)wcslen(hd), &hs);
                head_end += hs.cx;
            }
            for (int y = 0; y < th; y++)
                for (int x = 0; x < tw; x++) {
                    DWORD c = px[y * tw + x];
                    int a = (int)((c >> 16 & 255) * 30 + (c >> 8 & 255) * 59 + (c & 255) * 11) / 100;
                    int edge = x < e || y < e || x >= tw - e || y >= th - e;
                    int br = edge ? 0x5d : 10, bg = edge ? 0xc8 : 20, bb = edge ? 0xd2 : 36, ba = edge ? 230 : 184;
                    int tr = x <= head_end ? 0x5d : 0xd8, tg = x <= head_end ? 0xc8 : 0xe2, tb = x <= head_end ? 0xd2 : 0xee;
                    int R = br + (tr - br) * a / 255, Gc = bg + (tg - bg) * a / 255, B = bb + (tb - bb) * a / 255, A = ba + (255 - ba) * a / 255;
                    px[y * tw + x] = (DWORD)A << 24 | (DWORD)R << 16 | (DWORD)Gc << 8 | (DWORD)B;
                }
            if (!s_atex || s_atw != tw || s_ath != th) {
                SAFE_RELEASE(s_asrv); SAFE_RELEASE(s_atex);
                D3D11_TEXTURE2D_DESC td = { (UINT)tw, (UINT)th, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                            D3D11_BIND_SHADER_RESOURCE, 0, 0 };
                if (SUCCEEDED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &s_atex)))
                    ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)s_atex, NULL, &s_asrv);
                s_atw = tw; s_ath = th;
            }
            if (s_atex) ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)s_atex, 0, NULL, bits, (UINT)tw * 4, 0);
            SelectObject(dc, ob); DeleteObject(bm);
        }
        SelectObject(dc, of); DeleteObject(f); DeleteDC(dc);
        s_ahash = h;
    }
    if (!s_asrv) return;
    (void)below_fps;                                      /* top right: the game's messages use the top left */
    int x0 = W - s_atw - (int)(14 * k), y0 = (int)(52 * k);
    RECT d = { x0, y0, x0 + s_atw, y0 + s_ath };
    quad_draw(s_asrv, &d, NULL, s_atw, s_ath, 4, W, H, NULL);
}

/* ------------------------------------------------------------------ selection rings (3.9) */
/* d3d_device.c, on the game's thread while it draws: this player's selected units (the game's own
   "is it selected" test, the selection at player +0x9c0, vtable +0xc, as 0x5d8ce6 uses it) as
   x, y, z on the ground, a ring radius and 1 for heroes. Buildings keep the game's own outline.
   [Renderer] SelectionRings=0 turns them off; [Debug] RingTest=1 rings every unit (tests). */
/* the camera (0x918cd0): at +0x84 a 3x4 matrix whose columns are its right, forward and up directions and
   whose last column is its place; the 3D view's space is (right, forward, up) from that place. Out: the three
   directions (as rows) and the place. */
static volatile LONG s_want_idle;
int mi_in_match(void) { return s_in_match; }
int mi_camera(float M[12])
{
    const float *c = (const float *)(0x918cd0 + 0x84);
    if (!check_build() || !readable(c, 48)) return 0;
    for (int ax = 0; ax < 3; ax++) {                        /* right, forward, up */
        float l = 0;
        for (int r = 0; r < 3; r++) { M[ax * 3 + r] = c[r * 4 + ax]; l += c[r * 4 + ax] * c[r * 4 + ax]; }
        if (l < 0.9f || l > 1.1f) return 0;                 /* not a camera: another game build */
    }
    for (int r = 0; r < 3; r++) M[9 + r] = c[r * 4 + 3];
    return 1;
}
int mi_selected_units(float (*out)[5], int max)
{
    static int on = -1, test;
    if (on < 0) {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        on = GetPrivateProfileIntA("Renderer", "SelectionRings", 1, ini) != 0;
        test = GetPrivateProfileIntA("Debug", "RingTest", 0, ini);
    }
    if (!on || !s_in_match || !check_build() || !idle_build_ok()) return 0;
    if (test == 2) { test = 3; InterlockedExchange(&s_want_idle, 1); }     /* RingTest=2: select an idle citizen (tests) */
    int me = *(int *)EE_ME, n = 0, guard = 0;
    BYTE *pl = me >= 0 && me < 16 && readable((void *)(EE_PLAYERS + 4 * me), 4) ? *(BYTE **)(EE_PLAYERS + 4 * me) : NULL;
    if (!pl || !readable(pl + 0x9c0, 4) || !readable(pl + 0x450, 4)) return 0;
    BYTE *sel = *(BYTE **)(pl + 0x9c0);
    if (!sel || !readable(sel, 4) || !readable(*(BYTE **)sel + 0xc, 4)) return 0;
    typedef BYTE (__attribute__((thiscall)) *is_sel_fn)(void *, void *);
    is_sel_fn is_sel = *(is_sel_fn *)(*(BYTE **)sel + 0xc);
    if ((DWORD)(UINT_PTR)is_sel < 0x401000 || (DWORD)(UINT_PTR)is_sel > 0x800000) return 0;     /* the game's code */
    static const float rad[11] = { 0, 0.21f, 0.21f, 0.33f, 0.42f, 0.42f, 0.42f, 0.42f, 0.66f, 0, 0.25f };
    for (BYTE *e = *(BYTE **)(pl + 0x450); e && guard < 20000 && n < max; e = *(BYTE **)(e + 0x0c), guard++) {
        if (!readable(e, 0x40)) break;
        BYTE *u = *(BYTE **)(e + 0x30), *t = *(BYTE **)(e + 0x2c);
        if (!u || *(int *)(e + 0x3c) <= 0 || !*(DWORD *)(e + 0x14) || !readable(t + 0x4b8, 4) || !readable(u + 0x160, 4)) continue;
        int ut = *(int *)(t + 0x4b4), id = *(int *)(t + 0x4b8);
        int c = id >= 0 && id <= ARMY_MAXID ? army_cat[id] : 0;
        if (!c && ut != 6 && ut != 22 && ut != 13 && ut != 23 && ut != 26) continue;   /* only units: citizens, fishing boats, priests, the army */
        if (test != 1 && !(is_sel(sel, u) & 1)) continue;
        float r = ut == 6 ? 0.2f : ut == 22 ? 0.45f : c > 0 && c < 11 && rad[c] > 0 ? rad[c] : 0.2f;
        out[n][0] = *(float *)(u + 0x13c); out[n][1] = *(float *)(u + 0x14c); out[n][2] = *(float *)(u + 0x15c);
        out[n][3] = r; out[n][4] = c == 10 ? 1.0f : 0.0f;
        n++;
    }
    static int said;
    if (!said && n) { said = 1; ee_log("selection rings: on (%d selected, first at %.1f, %.1f, %.1f)", n, out[0][0], out[0][1], out[0][2]); }
    return n;
}

/* ------------------------------------------------------------------ the game's state */
typedef struct { int ok; double ms; float speed; int lock; int st[4]; int hotkeys; int idle; } State;
static State s_st;

static void read_state(void);
/* 3.9.7 (discord.c): how long the match has run in real seconds, about (game time over the game speed) */
double mi_match_seconds(void)
{
    if (!s_in_match || !check_build()) return -1;
    BYTE *w = *(BYTE **)EE_WORLD;
    if (!readable(w, 0xd4)) return -1;
    float ms = *(float *)(w + 0x94), sp = *(float *)EE_SPEED;
    if (!(ms >= 0 && ms < 1e9f) || !(sp > 0.05f && sp < 20.0f)) return -1;
    return ms / 1000.0 / sp;
}
static void read_state(void)
{
    State n;
    memset(&n, 0, sizeof n);
    BYTE *w = *(BYTE **)EE_WORLD;
    if (!readable(w, 0xd4)) { s_st.ok = 0; return; }
    n.ms = *(float *)(w + 0x94);
    n.speed = *(float *)EE_SPEED;
    n.lock = *(BYTE *)EE_LOCK != 0;
    int me = *(int *)EE_ME;
    BYTE *pl = me >= 0 && me < 16 && readable((void *)(EE_PLAYERS + 4 * me), 4) ? *(BYTE **)(EE_PLAYERS + 4 * me) : NULL;
    if (pl && readable(pl, EE_STATS_OFS + 0x300)) {
        BYTE *st = pl + EE_STATS_OFS;
        n.st[0] = stat_of(st, ST_KILLED); n.st[1] = stat_of(st, ST_LOST);
        n.st[2] = stat_of(st, ST_BLD_RAZED); n.st[3] = stat_of(st, ST_BLD_LOST);
        n.hotkeys = stat_of(st, ST_HOTKEYS);
    }
    n.idle = pl ? idle_citizens(pl) : 0;
    n.ok = n.ms >= 0 && n.ms < 1e9f && n.speed > 0.05f && n.speed < 20.0f;
    s_st = n;
}

/* ------------------------------------------------------------------ the speed buttons */
static volatile LONG s_want = -1;       /* a button was clicked: the speed to send at the next frame */
static volatile LONG s_want_idle;       /* 3.6: the idle citizens button was clicked */
static volatile LONG s_resend = -1;     /* the host puts its speed back (x100) */
static volatile LONG s_hotkey_presses;  /* counted at the start of the game's speed-hotkey function */
static double s_local_until;            /* a speed change of this PC's own is on its way until then */

static void send_speed(float f);
void mi_apply_pending(void)              /* called by Flip, outside the backend lock, on the game's thread */
{
    if (InterlockedExchange(&s_want_idle, 0) && check_build()) select_next_idle();
    if (InterlockedExchange(&s_want_jump, 0) && check_build()) jump_to_attack();     /* 3.9 */
    LONG r = InterlockedExchange(&s_resend, -1);
    if (r > 0 && check_build() && net_role() == 1) send_speed(r / 100.0f);
    LONG k = InterlockedExchange(&s_want, -1);
    if (k < 0 || k > 2 || !check_build()) return;
    int role = net_role();
    if (role == 2 || (*(BYTE *)EE_LOCK && role != 1)) return;     /* only the host sets the speed */
    s_local_until = ee_now() + 5000.0;
    send_speed(speeds[k]);
}

static void send_speed(float f)
{
    typedef void *(__cdecl *new_fn)(unsigned);
    typedef void *(__attribute__((thiscall)) *ctor_fn)(void *, DWORD);
    typedef void (__attribute__((thiscall)) *post_fn)(void *, void *, int);
    void *disp = *(void **)EE_DISPATCH;
    if (!readable(disp, 4)) return;
    void *m = ((new_fn)EE_NEW)(0x14);
    if (!m) return;
    DWORD bits;
    memcpy(&bits, &f, 4);
    ((ctor_fn)EE_SPEED_MSG)(m, bits);
    post_fn post = *(post_fn *)(*(BYTE **)disp + 0x18);
    post(disp, m, 0xff);
    ee_log("match info: game speed %.1f", f);
}

/* ------------------------------------------------------------------ multiplayer: only the host sets the speed */
static void hook_speed_hotkey(void)
{
    static int done;
    if (done++) return;
    BYTE *f = (BYTE *)0x64a2a3;
    static const BYTE pro[6] = { 0x55, 0x8b, 0xec, 0x83, 0xec, 0x1c };    /* push ebp / mov ebp, esp / sub esp, 1Ch */
    if (memcmp(f, pro, 6)) { ee_log("match info: the speed hotkey function differs, not counted"); return; }
    BYTE *stub = VirtualAlloc(NULL, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!stub) return;
    BYTE *p = stub;
    *p++ = 0xf0; *p++ = 0xff; *p++ = 0x05; *(DWORD *)p = (DWORD)&s_hotkey_presses; p += 4;      /* lock inc dword [counter] */
    memcpy(p, pro, 6); p += 6;
    *p++ = 0xe9; *(DWORD *)p = (DWORD)(f + 6) - (DWORD)(p + 4); p += 4;                         /* jmp back */
    DWORD old;
    VirtualProtect(f, 6, PAGE_EXECUTE_READWRITE, &old);
    f[0] = 0xe9; *(DWORD *)(f + 1) = (DWORD)stub - (DWORD)(f + 5); f[5] = 0x90;
    VirtualProtect(f, 6, old, &old);
    FlushInstructionCache(GetCurrentProcess(), f, 6);
}

static int s_lock_forced, s_lock_saved;
static int s_guard_on;
static float s_host_speed, s_prev_speed, s_prev_ms;
static double s_ms_moved;
static LONG s_hk_seen;

void mi_net_frame(void)                  /* every frame (backend_present) */
{
    if (!check_build()) return;
    hook_speed_hotkey();
    int role = net_role();
    /* a client with Re-Vision: the game's own speed hotkeys stay quiet on this PC */
    if (role == 2) {
        if (!s_lock_forced) { s_lock_saved = *(BYTE *)EE_LOCK; s_lock_forced = 1; ee_log("match info: client - the host sets the speed"); }
        if (!*(BYTE *)EE_LOCK) *(BYTE *)EE_LOCK = 1;
    } else if (s_lock_forced) { *(BYTE *)EE_LOCK = (BYTE)s_lock_saved; s_lock_forced = 0; }
    double now = ee_now();
    LONG hk = s_hotkey_presses;
    if (hk != s_hk_seen) { s_hk_seen = hk; if (role != 2) s_local_until = now + 5000.0; }
    BYTE *w = *(BYTE **)EE_WORLD;
    float ms = readable(w, 0xd4) ? *(float *)(w + 0x94) : -1.0f, sp = *(float *)EE_SPEED;
    if (ms != s_prev_ms) { s_prev_ms = ms; s_ms_moved = now; }
    int in_match = ms > 1500.0f && now - s_ms_moved < 10000.0;
    stock_frame();                                         /* 3.7: the next-age reminder */
    s_in_match = in_match;                                 /* 3.8: the army overview */
    if (in_match) army_count();
    if (in_match) age_update(ms); else memset(&s_age, 0, sizeof s_age);
    if (!role || !in_match) {
        if (!in_match && now - s_ms_moved >= 10000.0) s_guard_on = 0;
        if (!s_guard_on) s_prev_speed = sp;
        return;
    }
    if (!s_guard_on) { s_guard_on = 1; s_host_speed = s_prev_speed = sp; return; }
    if (fabsf(sp - s_prev_speed) < 0.01f) return;
    s_prev_speed = sp;
    wchar_t l1[96];
    if (role == 2) {
        _snwprintf(l1, 96, L"Game speed %.1fx, set by the host", sp);
        toast_show(l1, NULL, 3500);
    } else if (fabsf(sp - s_host_speed) < 0.01f) {
        /* the host's speed again */
    } else if (now < s_local_until) {
        s_host_speed = sp;                                          /* the host's own change */
        s_local_until = 0;
    } else {
        InterlockedExchange(&s_resend, (LONG)(s_host_speed * 100.0f + 0.5f));
        _snwprintf(l1, 96, L"Another player changed the game speed: back to %.1fx (the host sets the speed)", s_host_speed);
        toast_show(l1, NULL, 5000);
    }
}

/* ------------------------------------------------------------------ layout and drawing */
#define LW 290                           /* logical size of the block (pixels at 1440p, HUD 100%) */
#define LH 272
#define IDLE_X (topbar_on() ? 0 : 178)   /* 3.6: the idle citizens button, right of the match time (3.9.6: the whole row,
                                             the time is in the top bar) */
static RECT s_btn[3];                    /* the buttons on the game's screen */
static RECT s_area;                      /* the whole block on the game's screen */
static RECT s_idle_btn;                  /* 3.6: the idle citizens button */
static int s_idle_hover;
static DWORD s_shown_frame;
static ID3D11Texture2D *s_tex;
static ID3D11ShaderResourceView *s_srv;
static int s_tw, s_th;
static unsigned s_hash = 1;
static int s_hover = -1;
static float s_hud = -1;

static float hud_size(void)
{
    if (s_hud > 0) return s_hud;
    char p[MAX_PATH], t[16] = { 0 };
    snprintf(p, sizeof p, "%s\\EE2K-backup\\hudsize.txt", g_dir);
    FILE *f = fopen(p, "rb");
    int v = 100;
    if (f) {
        size_t n = fread(t, 1, 15, f);
        fclose(f);
        if (n >= 2 && (BYTE)t[0] == 0xff && (BYTE)t[1] == 0xfe) { char u[4] = { t[2], t[4], t[6], 0 }; v = atoi(u); }
        else v = atoi((BYTE)t[0] == 0xef ? t + 3 : t);
    }
    s_hud = (v >= 80 && v <= 200) ? v / 100.0f : 1.0f;
    return s_hud;
}

int gamma_inverse(int ch, int v);      /* dd_main.c: the game's gamma ramp, undone for our colours */
#define KEY 0x00ff00ffu
#define C(rgb) RGB((rgb) >> 16 & 255, (rgb) >> 8 & 255, (rgb) & 255)
static HFONT mkfont(float px, int bold) { return CreateFontW(-(int)(px + 0.5f), 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI"); }
static void rrect(HDC dc, float s, float x, float y, float w, float h, float r, COLORREF fill, COLORREF line, int lw)
{
    HPEN pen = line == (COLORREF)-1 ? (HPEN)GetStockObject(NULL_PEN) : CreatePen(PS_INSIDEFRAME, lw, line);
    HBRUSH br = fill == (COLORREF)-1 ? (HBRUSH)GetStockObject(NULL_BRUSH) : CreateSolidBrush(fill);
    HGDIOBJ op = SelectObject(dc, pen), ob = SelectObject(dc, br);
    RoundRect(dc, (int)(x * s), (int)(y * s), (int)((x + w) * s) + 1, (int)((y + h) * s) + 1, (int)(r * 2 * s), (int)(r * 2 * s));
    SelectObject(dc, op); SelectObject(dc, ob);
    if (line != (COLORREF)-1) DeleteObject(pen);
    if (fill != (COLORREF)-1) DeleteObject(br);
}
static void txt(HDC dc, float s, HFONT f, COLORREF c, float x, float y, float w, float h, UINT fmt, const wchar_t *t)
{
    RECT r = { (LONG)(x * s), (LONG)(y * s), (LONG)((x + w) * s), (LONG)((y + h) * s) };
    SelectObject(dc, f);
    SetTextColor(dc, c);
    DrawTextW(dc, t, -1, &r, fmt | DT_NOPREFIX);
}

static void render(float k)
{
    int w = (int)(LW * k + 0.5f), h = (int)(LH * k + 0.5f);
    float s = k * 2;
    int W2 = w * 2, H2 = h * 2;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W2; bi.bmiHeader.biHeight = -H2;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bm) { DeleteDC(dc); return; }
    HGDIOBJ obm = SelectObject(dc, bm);
    DWORD *px = bits;
    for (int i = 0; i < W2 * H2; i++) px[i] = 0x0c1628;     /* the unit panel's own flat colour (hudskin.py UNIT_PANEL):
                                                                 text edges blend into it, never into a key colour */
    SetBkMode(dc, TRANSPARENT);
    HFONT f_head = mkfont(14 * s, 1), f_time = mkfont(42 * s, 1), f_lab = mkfont(14 * s, 0), f_val = mkfont(18 * s, 1),
          f_btn = mkfont(17 * s, 1), f_btn2 = mkfont(17 * s, 0), f_idle = mkfont(26 * s, 1);
    HGDIOBJ of = SelectObject(dc, f_head);
    const COLORREF cy = C(0x5dc8d2), tx = C(0xe2e8f2), dim = C(0x7d8ea6), line = C(0x22384f);
    wchar_t b[64];
    int top = topbar_on();
    if (!top) {   /* match time (3.9.6: in the top bar instead) */
        txt(dc, s, f_head, cy, 0, 0, LW, 18, DT_LEFT | DT_SINGLELINE, L"MATCH TIME");
        long sec = s_st.ok ? (long)(s_st.ms / 1000.0) : 0;
        if (sec >= 3600) _snwprintf(b, 64, L"%ld:%02ld:%02ld", sec / 3600, sec / 60 % 60, sec % 60);
        else _snwprintf(b, 64, L"%02ld:%02ld", sec / 60, sec % 60);
        txt(dc, s, f_time, tx, -2, 14, LW, 50, DT_LEFT | DT_SINGLELINE, b);
    }
    {   /* 3.6: idle citizens, a button that selects the next one */
        float x = IDLE_X, y = 6, bw2 = LW - IDLE_X, bh = 56;
        int any = s_st.idle > 0;
        COLORREF fill = s_idle_hover ? C(0x13263f) : C(0x0c1729);
        COLORREF edge = any ? (s_idle_hover ? C(0xf0c16a) : C(0x9a7a3c)) : C(0x2a4560);
        rrect(dc, s, x, y, bw2, bh, 8, fill, edge, (int)((any ? 2 : 1) * s));
        _snwprintf(b, 64, L"%d", s_st.idle);
        if (top) {                                         /* 3.9.6: one wide row, the count on the right */
            txt(dc, s, f_val, any ? C(0xe8c98a) : dim, x + 16, y, bw2 - 32, bh, DT_LEFT | DT_SINGLELINE | DT_VCENTER, L"Idle citizens");
            txt(dc, s, f_idle, any ? C(0xffffff) : dim, x + 16, y, bw2 - 32, bh, DT_RIGHT | DT_SINGLELINE | DT_VCENTER, b);
        } else {
            txt(dc, s, f_lab, any ? C(0xe8c98a) : dim, x, y + 4, bw2, 18, DT_CENTER | DT_SINGLELINE, L"Idle citizens");
            txt(dc, s, f_idle, any ? C(0xffffff) : dim, x, y + 20, bw2, 34, DT_CENTER | DT_SINGLELINE | DT_VCENTER, b);
        }
    }
    rrect(dc, s, 0, 70, LW, 1, 0, line, (COLORREF)-1, 0);
    /* statistics */
    txt(dc, s, f_head, cy, 0, 80, LW, 18, DT_LEFT | DT_SINGLELINE, L"STATISTICS");
    if (s_age.next && !top) {                              /* 3.7: the next age (3.9.6: on the age name in the top bar) */
        if (s_age.busy) txt(dc, s, f_lab, dim, 90, 80, LW - 90, 18, DT_RIGHT | DT_SINGLELINE, L"next age: researching");
        else if (s_age.ready) txt(dc, s, f_head, C(0xf0c16a), 90, 80, LW - 90, 18, DT_RIGHT | DT_SINGLELINE, L"NEXT AGE: READY");
        else {
            static const wchar_t *rn[3] = { L"food", L"gold", L"iron" };
            wchar_t m[64] = L"age needs ";
            int first = 1;
            for (int i = 0; i < 3; i++)
                if (s_age.miss[i]) { _snwprintf(m + wcslen(m), 20, L"%s%d %s", first ? L"" : L", ", s_age.miss[i], rn[i]); first = 0; }
            txt(dc, s, f_lab, dim, 90, 80, LW - 90, 18, DT_RIGHT | DT_SINGLELINE | DT_END_ELLIPSIS, m);
        }
    }
    static const wchar_t *lab[4] = { L"Units killed", L"Units lost", L"Buildings razed", L"Buildings lost" };
    for (int i = 0; i < 4; i++) {
        float x = (i % 2) * (LW / 2.0f + 4), y = 100 + (i / 2) * 46, cw = LW / 2.0f - 4;
        rrect(dc, s, x, y, cw, 40, 6, C(0x0a1323), line, (int)s);
        txt(dc, s, f_lab, dim, x + 10, y + 3, cw - 14, 18, DT_LEFT | DT_SINGLELINE, lab[i]);
        _snwprintf(b, 64, L"%d", s_st.st[i]);
        txt(dc, s, f_val, tx, x + 10, y + 17, cw - 14, 22, DT_LEFT | DT_SINGLELINE, b);
    }
    rrect(dc, s, 0, 196, LW, 1, 0, line, (COLORREF)-1, 0);
    /* game speed */
    txt(dc, s, f_head, cy, 0, 206, LW, 18, DT_LEFT | DT_SINGLELINE, L"GAME SPEED");
    int role = net_role(), off = role == 2;               /* 3.9.5: single player is never locked */
    if (role == 2) _snwprintf(b, 64, L"%.1fx  \x00b7  set by the host", s_st.speed);
    else if (role == 1) _snwprintf(b, 64, L"%.1fx  \x00b7  you are the host", s_st.speed);
    else _snwprintf(b, 64, s_st.lock ? L"locked by the host" : L"%.1fx", s_st.speed);
    txt(dc, s, f_lab, dim, 0, 206, LW, 18, DT_RIGHT | DT_SINGLELINE, b);
    static const wchar_t *bl[3] = { L"Normal", L"2x", L"3x" };
    float bw = (LW - 14) / 3.0f;
    for (int i = 0; i < 3; i++) {
        float x = i * (bw + 7), y = 230;
        int sel = s_st.ok && s_st.speed > speeds[i] - 0.05f && s_st.speed < speeds[i] + 0.05f;
        int hov = s_hover == i && !off;
        COLORREF fill = sel ? C(0x1c4a6e) : hov ? C(0x13263f) : C(0x0c1729);
        COLORREF edge = off ? C(0x22384f) : sel ? cy : hov ? C(0x4a9aa6) : C(0x2a4560);
        rrect(dc, s, x, y, bw, 38, 8, fill, edge, (int)((sel ? 2 : 1) * s));
        txt(dc, s, sel ? f_btn : f_btn2, off ? (sel ? C(0x8a9ab0) : C(0x4a5a6c)) : sel ? C(0xffffff) : hov ? C(0xe6f4ff) : C(0xa9b8cc),
            x, y, bw, 38, DT_CENTER | DT_SINGLELINE | DT_VCENTER, bl[i]);
    }
    GdiFlush();
    SelectObject(dc, of);
    HFONT fs[] = { f_head, f_time, f_lab, f_val, f_btn, f_btn2, f_idle };
    for (size_t i = 0; i < sizeof fs / sizeof fs[0]; i++) DeleteObject(fs[i]);
    DWORD *out = malloc((size_t)w * h * 4);
    if (out) {
        for (int y = 0; y < h; y++)                      /* 2x2 down to 1: alpha from the key colour */
            for (int x = 0; x < w; x++) {
                int r = 0, g = 0, bb = 0, n = 0;
                for (int j = 0; j < 2; j++)
                    for (int i = 0; i < 2; i++) {
                        DWORD c = px[(y * 2 + j) * W2 + x * 2 + i] & 0xffffff;
                        if (c == KEY) continue;
                        r += c >> 16 & 255; g += c >> 8 & 255; bb += c & 255; n++;
                    }
                out[y * w + x] = n ? (DWORD)(n * 255 / 4) << 24 | (DWORD)gamma_inverse(0, r / n) << 16 |
                                     (DWORD)gamma_inverse(1, g / n) << 8 | (DWORD)gamma_inverse(2, bb / n) : 0;
            }
        if (!s_tex || s_tw != w || s_th != h) {
            SAFE_RELEASE(s_srv); SAFE_RELEASE(s_tex);
            D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                        D3D11_BIND_SHADER_RESOURCE, 0, 0 };
            if (SUCCEEDED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &s_tex)))
                ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)s_tex, NULL, &s_srv);
            s_tw = w; s_th = h;
        }
        if (s_tex) ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)s_tex, 0, NULL, out, (UINT)w * 4, 0);
        free(out);
    }
    SelectObject(dc, obm); DeleteObject(bm); DeleteDC(dc);
}

void mi_release(void) { SAFE_RELEASE(s_srv); SAFE_RELEASE(s_tex); s_tw = s_th = 0; s_hash = 1; }

/* the game's mouse cursor: where the cursor thread last drew it (dd_main.c) */
int g_cursor_x = -1000, g_cursor_y = -1000;

/* d3d_device.c: the unit panel's background was just drawn (box b, game pixels) */
void mi_draw_in_panel(const RECT *b)
{
    if (s_shown_frame == G.frames + 1 || !check_build()) return;
    read_state();
    if (!s_st.ok) return;
    float hud = hud_size();
    float right = (G.rt_w - G.rt_h * 4.0f / 3.0f * hud) / 2.0f;    /* where the unit information starts */
    float ph = (float)(b->bottom - b->top);
    float k = G.rt_h / 1440.0f * hud;
    if (LH * k > ph - 16 * k) k = (ph - 16 * k) / LH;
    float margin = 24 * k;
    if (LW * k + 2 * margin > right) {                               /* no room (large HUD on a 16:9 screen) */
        float k2 = (right - 2 * margin) / LW;
        if (k2 < G.rt_h / 1440.0f * 0.8f) { s_area.right = 0; return; }
        k = k2;
    }
    int w = (int)(LW * k + 0.5f), h = (int)(LH * k + 0.5f);
    int x0 = (int)margin, y0 = b->top + (int)((ph - h) / 2.0f + 6 * k);
    SetRect(&s_area, x0, y0, x0 + w, y0 + h);
    float bw = (LW - 14) / 3.0f;
    for (int i = 0; i < 3; i++)
        SetRect(&s_btn[i], x0 + (int)(i * (bw + 7) * k), y0 + (int)(230 * k), x0 + (int)((i * (bw + 7) + bw) * k), y0 + (int)(268 * k));
    SetRect(&s_idle_btn, x0 + (int)(IDLE_X * k), y0 + (int)(6 * k), x0 + w, y0 + (int)(62 * k));
    s_idle_hover = idle_build_ok() && g_cursor_x >= s_idle_btn.left && g_cursor_x < s_idle_btn.right &&
                   g_cursor_y >= s_idle_btn.top && g_cursor_y < s_idle_btn.bottom;
    s_hover = -1;
    for (int i = 0; i < 3; i++)
        if (g_cursor_x >= s_btn[i].left && g_cursor_x < s_btn[i].right && g_cursor_y >= s_btn[i].top && g_cursor_y < s_btn[i].bottom) s_hover = i;
    unsigned hsh = 2166136261u;
#define MIX(v) hsh = (hsh ^ (unsigned)(v)) * 16777619u
    MIX((long)(s_st.ms / 1000.0)); MIX((int)(s_st.speed * 100)); MIX(s_st.lock); MIX(s_hover + 2); MIX(net_role() + 5);
    for (int i = 0; i < 4; i++) MIX(s_st.st[i]);
    MIX(s_st.idle + 7); MIX(s_idle_hover + 11);
    MIX(s_age.next); MIX(s_age.ready); MIX(s_age.busy); MIX(s_age.miss[0]); MIX(s_age.miss[1]); MIX(s_age.miss[2]);
    MIX(w); MIX(h); MIX(gamma_inverse(0, 200)); MIX(gamma_inverse(2, 210));
    if (!s_tex || hsh != s_hash) { render(k); s_hash = hsh; }
    if (!s_srv) return;
    ID3D11RenderTargetView *rtv = active_rtv();
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &rtv, NULL);
    quad_draw(s_srv, &s_area, NULL, s_tw, s_th, 4, G.rt_w, G.rt_h, NULL);
    device_invalidate_rt();
    s_shown_frame = G.frames + 1;
    static int said;
    if (!said++) ee_log("match info: shown at %ld,%ld-%ld,%ld (HUD %.0f%%)", s_area.left, s_area.top, s_area.right, s_area.bottom, hud * 100);
}

/* panel.c's input hook: a left click at the game's cursor. Returns 1 when it hit the block (the
   game does not get that click). */
int mi_click(void)
{
    if (!s_ok || s_shown_frame + 3 < G.frames + 1 || s_area.right <= s_area.left) return 0;
    if (g_cursor_x < s_area.left || g_cursor_x >= s_area.right || g_cursor_y < s_area.top || g_cursor_y >= s_area.bottom) return 0;
    if (g_cursor_x >= s_idle_btn.left && g_cursor_x < s_idle_btn.right && g_cursor_y >= s_idle_btn.top && g_cursor_y < s_idle_btn.bottom) {
        if (idle_build_ok()) InterlockedExchange(&s_want_idle, 1);
        return 1;
    }
    int role = net_role(), off = role == 2;               /* 3.9.5 */
    for (int i = 0; i < 3; i++)
        if (g_cursor_x >= s_btn[i].left && g_cursor_x < s_btn[i].right && g_cursor_y >= s_btn[i].top && g_cursor_y < s_btn[i].bottom) {
            if (off) toast_show(L"Only the host can change the game speed", NULL, 3000);
            else InterlockedExchange(&s_want, i);
        }
    return 1;
}

void mi_probe(void)
{
    char ini[MAX_PATH];
    snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
    static int on = -1;
    if (on < 0) on = GetPrivateProfileIntA("Debug", "MatchProbe", 0, ini);
    if (!on || !check_build()) return;
    if (on >= 2) {                                   /* test harness: the cursor for closed-loop steering */
        static int lx = -1, ly = -1;
        if (g_cursor_x != lx || g_cursor_y != ly) {
            lx = g_cursor_x; ly = g_cursor_y;
            char p[MAX_PATH];
            snprintf(p, sizeof p, "%s\\ee2k_cursor.txt", g_dir);
            FILE *f = fopen(p, "w");
            if (f) { fprintf(f, "%d %d\n", lx, ly); fclose(f); }
        }
    }
    static double last;
    double now = ee_now();
    if (now - last < 10000.0) return;
    last = now;
    read_state();
    BYTE *g = *(BYTE **)0x917bb8;
    ee_log("probe: ok %d time %.0f speed %.2f lock %d killed %d lost %d razed %d blost %d hotkeys %d cursor %d,%d min %.2f max %.2f step %.2f",
           s_st.ok, s_st.ms, s_st.speed, s_st.lock, s_st.st[0], s_st.st[1], s_st.st[2], s_st.st[3], s_st.hotkeys, g_cursor_x, g_cursor_y,
           readable(g, 0x4d4) ? *(float *)(g + 0x4b4) : -1.f, readable(g, 0x4d4) ? *(float *)(g + 0x4b8) : -1.f,
           readable(g, 0x4d4) ? *(float *)(g + 0x4d0) : -1.f);
    if (on >= 3) {                                   /* 3.5 research: every player's statistics series */
        static int dumped;
        if (!s_st.ok || s_st.ms < 5000 || dumped++) return;
        {   /* where is the player's name? search memory for it (UTF-16 and ANSI) and for pointers to it */
            const char *nm = "Unknown920";
            wchar_t wn[16]; for (int i = 0; i < 11; i++) wn[i] = (wchar_t)nm[i];
            BYTE *a = (BYTE *)0x10000; MEMORY_BASIC_INFORMATION mi; int found = 0;
            static BYTE *hits[16]; int nh = 0;
            while (VirtualQuery(a, &mi, sizeof mi) && (BYTE *)mi.BaseAddress < (BYTE *)0x7ff00000) {
                if (mi.State == MEM_COMMIT && (mi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY)) && !(mi.Protect & PAGE_GUARD)) {
                    BYTE *b = mi.BaseAddress, *e = b + mi.RegionSize;
                    for (BYTE *q = b; q + 22 < e; q++) {
                        if (q[0] == 'U' && !memcmp(q, nm, 10) && found < 12) { ee_log("series: name ANSI at %p", (void *)q); found++; if (nh < 16) hits[nh++] = q; }
                        if (q[0] == 'U' && !q[1] && !memcmp(q, wn, 20) && found < 12) { ee_log("series: name UTF-16 at %p", (void *)q); found++; if (nh < 16) hits[nh++] = q; }
                    }
                }
                a = (BYTE *)mi.BaseAddress + mi.RegionSize;
            }
            /* pointers to those copies from the exe's data and from the player objects */
            for (int h = 0; h < nh; h++) {
                for (BYTE *q = (BYTE *)0x8c0000; q < (BYTE *)0x960000; q += 4)
                    if (readable(q, 4) && *(BYTE **)q >= hits[h] - 8 && *(BYTE **)q <= hits[h]) ee_log("series:   exe %p -> %p", (void *)q, *(void **)q);
                for (int pi = 0; pi < 10; pi++) {
                    BYTE *pl = readable((void *)(EE_PLAYERS + 4 * pi), 4) ? *(BYTE **)(EE_PLAYERS + 4 * pi) : NULL;
                    if (!pl || !readable(pl, 0x2000)) continue;
                    for (int o = 0; o < 0x2000; o += 4) if (*(BYTE **)(pl + o) >= hits[h] - 8 && *(BYTE **)(pl + o) <= hits[h]) ee_log("series:   player %d +%03x -> %p", pi, o, *(void **)(pl + o));
                }
            }
            /* every pointer anywhere to the UTF-16 copy, and what points at the block that holds it */
            for (int h = 0; h < nh; h++) {
                if (hits[h][1]) continue;                               /* UTF-16 only */
                a = (BYTE *)0x10000; int nf = 0;
                while (VirtualQuery(a, &mi, sizeof mi) && (BYTE *)mi.BaseAddress < (BYTE *)0x7ff00000 && nf < 10) {
                    if (mi.State == MEM_COMMIT && (mi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY)) && !(mi.Protect & PAGE_GUARD)) {
                        BYTE *b = mi.BaseAddress, *e = b + mi.RegionSize;
                        for (BYTE *q = b; q + 4 <= e && nf < 10; q += 4) {
                            BYTE *v = *(BYTE **)q;
                            if (v >= hits[h] - 8 && v <= hits[h]) {
                                ee_log("series:   ptr at %p -> %p; dwords before: %08x %08x %08x %08x", (void *)q, (void *)v,
                                       *(int *)(q - 16), *(int *)(q - 12), *(int *)(q - 8), *(int *)(q - 4));
                                nf++;
                                /* who points at this holder (up to 0x40 before it)? */
                                BYTE *a2 = (BYTE *)0x10000; MEMORY_BASIC_INFORMATION m2; int n2 = 0;
                                while (VirtualQuery(a2, &m2, sizeof m2) && (BYTE *)m2.BaseAddress < (BYTE *)0x7ff00000 && n2 < 6) {
                                    if (m2.State == MEM_COMMIT && (m2.Protect & (PAGE_READWRITE | PAGE_WRITECOPY)) && !(m2.Protect & PAGE_GUARD)) {
                                        BYTE *b2 = m2.BaseAddress, *e2 = b2 + m2.RegionSize;
                                        for (BYTE *r = b2; r + 4 <= e2 && n2 < 6; r += 4) {
                                            BYTE *w = *(BYTE **)r;
                                            if (w >= q - 0x40 && w <= q) { ee_log("series:     holder %p (+%d) is pointed to from %p", (void *)w, (int)(q - w), (void *)r); n2++; }
                                        }
                                    }
                                    a2 = (BYTE *)m2.BaseAddress + m2.RegionSize;
                                }
                            }
                        }
                    }
                    a = (BYTE *)mi.BaseAddress + mi.RegionSize;
                }
            }
            for (int pi = 0; pi < 9; pi++) ee_log("series: player %d object %p", pi, readable((void *)(EE_PLAYERS + 4 * pi), 4) ? *(void **)(EE_PLAYERS + 4 * pi) : NULL);
            BYTE *g = *(BYTE **)0x917bb8;
            ee_log("series: settings object %p, me %d", (void *)g, *(int *)EE_ME);
            for (int h = 0; h < nh; h++)
                for (int o = 0; g && o < 0x3000 && readable(g + o, 4); o += 4)
                    if (*(BYTE **)(g + o) >= hits[h] - 8 && *(BYTE **)(g + o) <= hits[h]) ee_log("series:   settings +%04x -> %p", o, *(void **)(g + o));
            /* the player objects: any pointer to a UTF-16 text (UWideString buffers) in the first 0x2000 bytes */
            for (int pi = 1; pi < 9; pi++) {
                BYTE *pl = readable((void *)(EE_PLAYERS + 4 * pi), 4) ? *(BYTE **)(EE_PLAYERS + 4 * pi) : NULL;
                if (!pl || !readable(pl, 0x2000)) continue;
                for (int o = 0; o < 0x2000; o += 4) {
                    BYTE *q = *(BYTE **)(pl + o);
                    if (!readable(q, 12)) continue;
                    int k = 0; char t[40];
                    while (k < 39 && readable(q + 2 * k, 2) && q[2 * k] >= ' ' && q[2 * k] < 127 && !q[2 * k + 1]) { t[k] = (char)q[2 * k]; k++; }
                    t[k] = 0;
                    if (k >= 4 && readable(q + 2 * k, 2) && !q[2 * k] && !q[2 * k + 1]) ee_log("series: p%d +%04x -> \"%s\"", pi, o, t);
                }
            }
        }
        for (int pi = 0; pi < 10; pi++) {
            BYTE *pl = readable((void *)(EE_PLAYERS + 4 * pi), 4) ? *(BYTE **)(EE_PLAYERS + 4 * pi) : NULL;
            if (!pl || !readable(pl, 0x800)) { ee_log("series: player %d none", pi); continue; }
            /* any UTF-16 text in the first 0x800 bytes or behind pointers there (the name, the civilization) */
            for (int o = 0; o < 0x800; o += 4) {
                BYTE *q = *(BYTE **)(pl + o);
                if (readable(q, 64) && q[0] >= 'A' && q[0] <= 'z' && !q[1] && q[2] >= ' ' && !q[3] && q[4] >= ' ' && !q[5]) {
                    char t[40]; int k;
                    for (k = 0; k < 39 && q[2 * k] && !q[2 * k + 1]; k++) t[k] = (char)q[2 * k];
                    t[k] = 0;
                    if (k >= 3) ee_log("series: player %d +%03x -> \"%s\"", pi, o, t);
                }
                if (readable(q, 8) && readable(*(BYTE **)q, 64)) {
                    BYTE *q2 = *(BYTE **)(q + 4);
                    if (readable(q2, 16) && q2[0] >= 'A' && q2[0] <= 'z' && !q2[1] && q2[2] >= ' ' && !q2[3]) {
                        char t[40]; int k;
                        for (k = 0; k < 39 && q2[2 * k] && !q2[2 * k + 1]; k++) t[k] = (char)q2[2 * k];
                        t[k] = 0;
                        if (k >= 3) ee_log("series: player %d +%03x ->+4 \"%s\"", pi, o, t);
                    }
                }
            }
            {   /* the block before the series and the statistics header */
                char line[600]; int L = snprintf(line, sizeof line, "series: p%d stats hdr:", pi);
                for (int o = 0; o < 0x18; o += 4) L += snprintf(line + L, sizeof line - L, " %08x", *(int *)(pl + EE_STATS_OFS + o));
                ee_log("%s  world time %.0f", line, s_st.ms);
            }
            ee_log("series: player %d at %p, ints +460..+4a8: %d %d %d %d %d %d %d %d", pi, (void *)pl, *(int *)(pl + 0x460), *(int *)(pl + 0x464),
                   *(int *)(pl + 0x468), *(int *)(pl + 0x46c), *(int *)(pl + 0x470), *(int *)(pl + 0x474), *(int *)(pl + 0x478), *(int *)(pl + 0x47c));
            BYTE *st = pl + EE_STATS_OFS;
            for (int k = 0; k < 32; k++) {
                BYTE *e = st + (3 * k + 3) * 8;
                if (!readable(e, 12)) break;
                BYTE *b = *(BYTE **)(e + 4), *en = *(BYTE **)(e + 8);
                int n = b && en > b && readable(b, (size_t)(en - b)) ? (int)((en - b) / 8) : 0;
                char line[4000]; int L = snprintf(line, sizeof line, "series: p%d s%02d n=%d hdr %08x e0 %08x e1 %08x:", pi, k, n, *(int *)e, *(int *)(e + 4) == 0, *(int *)(e - 8));
                for (int j = 0; j < n && L < 3900; j++) L += snprintf(line + L, sizeof line - L, " (%d,%d)", ((int *)b)[2 * j], ((int *)b)[2 * j + 1]);
                ee_log("%s", line);
            }
        }
    }
}

/* ------------------------------------------------------------------ the top bar (3.9.6) */
/* The match time sits left of the age name, where the era icons were (the HUD atlases no longer draw
   them), and the pointer on the age name shows what the next age still needs. Drawn right after the
   text of the DC session that drew the age name (text.c): over the bar and its text, under the cursor.
   [Renderer] TopBar=0 puts the time back in the match block and leaves the bar alone. */
static RECT s_title;                         /* the age name's text box (game pixels) */
static ID3D11Texture2D *s_ctex, *s_ttex;
static ID3D11ShaderResourceView *s_csrv, *s_tsrv;
static int s_ctw, s_cth, s_ttw, s_tth;
static unsigned s_chash, s_thash;
static DWORD s_top_frame;

static int topbar_on(void)
{
    static int v = -1;
    if (v < 0) {
        char ini[MAX_PATH];
        snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir);
        v = GetPrivateProfileIntA("Renderer", "TopBar", 1, ini) != 0;
    }
    return v;
}
void mi_note_title(int x, int y, int w, int h) { SetRect(&s_title, x, y, x + w, y + h); }

static void upload_bgra(const DWORD *px, int w, int h, ID3D11Texture2D **tex, ID3D11ShaderResourceView **srv, int *tw, int *th)
{
    if (!*tex || *tw != w || *th != h) {
        SAFE_RELEASE(*srv); SAFE_RELEASE(*tex);
        D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (SUCCEEDED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, tex)))
            ID3D11Device_CreateShaderResourceView(G.dev, (ID3D11Resource *)*tex, NULL, srv);
        *tw = w; *th = h;
    }
    if (*tex) ID3D11DeviceContext_UpdateSubresource(G.ctx, (ID3D11Resource *)*tex, 0, NULL, px, (UINT)w * 4, 0);
}
static HDC dib(int w, int h, DWORD **bits, HBITMAP *bm, HGDIOBJ *old)
{
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    HDC dc = CreateCompatibleDC(NULL);
    *bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)bits, NULL, 0);
    if (!*bm) { DeleteDC(dc); return NULL; }
    *old = SelectObject(dc, *bm);
    SetBkMode(dc, TRANSPARENT);
    return dc;
}

/* the clock and the time: white on black at 4x, its coverage as alpha; the clock cyan, the digits light */
#define SS 4
static void make_clock(const wchar_t *t, float bar, float room)
{
    float fpx = bar * 0.60f;
    HFONT f = NULL;
    SIZE sz = { 0, 0 };
    HDC m = CreateCompatibleDC(NULL);
    for (int tries = 0; tries < 6; tries++) {             /* smaller when the bookend is narrow */
        if (f) DeleteObject(f);
        f = CreateFontW(-(int)(fpx * SS + 0.5f), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
        HGDIOBJ o = SelectObject(m, f);
        GetTextExtentPoint32W(m, t, (int)wcslen(t), &sz);
        SelectObject(m, o);
        if ((sz.cx / (float)SS + fpx * 1.35f) <= room * 0.94f) break;
        fpx *= 0.9f;
    }
    DeleteDC(m);
    float r = fpx * 0.46f * SS, lw = fpx * 0.12f * SS, gap = fpx * 0.40f * SS;
    if (lw < SS) lw = SS;
    int h = (int)(bar + 0.5f), w = (int)((2 * r + lw + gap + sz.cx) / SS + 3);
    int W2 = w * SS, H2 = h * SS;
    DWORD *bits; HBITMAP bm; HGDIOBJ ob;
    HDC dc = dib(W2, H2, &bits, &bm, &ob);
    if (!dc) { DeleteObject(f); return; }
    memset(bits, 0, (size_t)W2 * H2 * 4);
    float cx = SS + lw / 2 + r, cy = H2 / 2.0f;
    HPEN pen = CreatePen(PS_SOLID, (int)lw, RGB(255, 255, 255));
    HGDIOBJ op = SelectObject(dc, pen), obr = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Ellipse(dc, (int)(cx - r), (int)(cy - r), (int)(cx + r), (int)(cy + r));
    MoveToEx(dc, (int)cx, (int)cy, NULL); LineTo(dc, (int)cx, (int)(cy - r * 0.62f));
    MoveToEx(dc, (int)cx, (int)cy, NULL); LineTo(dc, (int)(cx + r * 0.50f), (int)cy);
    SelectObject(dc, op); SelectObject(dc, obr); DeleteObject(pen);
    int icon_end = (int)(cx + r + lw);
    HGDIOBJ of = SelectObject(dc, f);
    SetTextColor(dc, RGB(255, 255, 255));
    RECT tr = { icon_end + (int)gap - (int)lw, 0, W2, H2 };
    DrawTextW(dc, t, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    GdiFlush();
    SelectObject(dc, of); DeleteObject(f);
    DWORD *out = malloc((size_t)w * h * 4);
    if (out) {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int a = 0;
                for (int j = 0; j < SS; j++)
                    for (int i = 0; i < SS; i++) a += bits[(y * SS + j) * W2 + x * SS + i] >> 8 & 255;
                a /= SS * SS;
                DWORD c = x * SS < icon_end ? 0x5dc8d2 : 0xe8eef6;
                out[y * w + x] = (DWORD)a << 24 | (DWORD)gamma_inverse(0, c >> 16 & 255) << 16 |
                                 (DWORD)gamma_inverse(1, c >> 8 & 255) << 8 | (DWORD)gamma_inverse(2, c & 255);
            }
        upload_bgra(out, w, h, &s_ctex, &s_csrv, &s_ctw, &s_cth);
        free(out);
    }
    SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc);
}
#undef SS

/* the next age's tooltip: an opaque panel (with its pointer) on the key colour at 2x, as the match block.
   3.9.9: the price the game asks (all five resources it may ask for); while researched, how far it is. */
static void make_tip(float f)
{
    static const wchar_t *rn[5] = { L"Food", L"Wood", L"Stone", L"Gold", L"Iron" }, *rl[5] = { L"food", L"wood", L"stone", L"gold", L"iron" };
    static const DWORD rc[5] = { 0xe8a25a, 0xc8a070, 0xb0b4bc, 0xf0c95a, 0x8fa3b8 };
    int col[5], n = 0;
    for (int i = 0; i < 5; i++) if (s_age.need[i] > 0) col[n++] = i;
    wchar_t name[64], msg[128], b[48], head[32];
    techtree_age_name(s_age.next, name, 64);
    int busy = s_age.busy;
    wcscpy(head, busy ? L"RESEARCHING" : L"NEXT AGE");
    if (busy) {
        if (s_age.pct >= 0 && s_st.speed > 0.05f) {
            long sec = (long)(s_age.left_ms / 1000.0 / s_st.speed + 0.5);
            _snwprintf(msg, 128, L"About %ld:%02ld left at this game speed", sec / 60, sec % 60);
        } else wcscpy(msg, L"Researching it now");
    } else if (s_age.ready) wcscpy(msg, L"READY: research it at your Town Center or Capitol");
    else {
        wcscpy(msg, L"Still needed: ");
        int first = 1;
        for (int i = 0; i < 5; i++)
            if (s_age.miss5[i]) { _snwprintf(msg + wcslen(msg), 128 - wcslen(msg), L"%s%d %s", first ? L"" : L", ", s_age.miss5[i], rl[i]); first = 0; }
    }
    float s = f * 2;                                         /* drawn at 2x */
    HFONT f_head = mkfont(19 * s, 1), f_name = mkfont(24 * s, 1), f_lab = mkfont(19 * s, 0), f_val = mkfont(19 * s, 1), f_msg = mkfont(18 * s, 0);
    HDC m = CreateCompatibleDC(NULL);
    SIZE hs, ns, ms;
    SelectObject(m, f_head); GetTextExtentPoint32W(m, head, (int)wcslen(head), &hs);
    SelectObject(m, f_name); GetTextExtentPoint32W(m, name, (int)wcslen(name), &ns);
    SelectObject(m, f_msg); GetTextExtentPoint32W(m, msg, (int)wcslen(msg), &ms);
    DeleteDC(m);
    float LWt = busy ? 560 : 22 * 2 + n * 190 + (n > 1 ? (n - 1) * 22 : 0);
    float a1 = (hs.cx + ns.cx) / s + 14 + 44 + (busy ? 70 : 0), a2 = ms.cx / s + 44;
    if (LWt < a1) LWt = a1;
    if (LWt < a2) LWt = a2;
    float AR = 10, PH = busy ? 118 : 124;                   /* pointer height, panel height */
    int w = (int)(LWt * f + 0.5f) & ~1, h = (int)((PH + AR) * f + 0.5f);
    int W2 = w * 2, H2 = h * 2;
    DWORD *px; HBITMAP bm; HGDIOBJ ob;
    HDC dc = dib(W2, H2, &px, &bm, &ob);
    if (!dc) goto fonts;
    for (int i = 0; i < W2 * H2; i++) px[i] = KEY;
    const COLORREF cyan = C(0x5dc8d2), gold = C(0xf0c16a), tx = C(0xe2e8f2), dim = C(0x9aaac0), green = C(0x7cf0a0);
    float pw = w / f;
    rrect(dc, s, 0, AR, pw, PH, 8, C(0x0a1424), cyan, (int)(2 * s));
    {
        HBRUSH br = CreateSolidBrush(cyan);
        HGDIOBJ obr = SelectObject(dc, br), op = SelectObject(dc, GetStockObject(NULL_PEN));
        POINT pt[3] = { { (LONG)((pw / 2 - AR) * s), (LONG)(AR * s + 2 * s) }, { (LONG)((pw / 2 + AR) * s), (LONG)(AR * s + 2 * s) },
                        { (LONG)(pw / 2 * s), 0 } };
        Polygon(dc, pt, 3);
        SelectObject(dc, obr); SelectObject(dc, op); DeleteObject(br);
    }
    float y0 = AR;
    txt(dc, s, f_head, cyan, 22, y0 + 16, 300, 26, DT_LEFT | DT_SINGLELINE, head);
    txt(dc, s, f_name, gold, 22 + hs.cx / s + 14, y0 + 11, pw - 44, 32, DT_LEFT | DT_SINGLELINE, name);
    if (busy) {
        int pct = s_age.pct < 0 ? 0 : s_age.pct;
        if (s_age.pct >= 0) { _snwprintf(b, 48, L"%d %%", pct); txt(dc, s, f_name, C(0xffffff), 22, y0 + 11, pw - 44, 32, DT_RIGHT | DT_SINGLELINE, b); }
        rrect(dc, s, 22, y0 + 54, pw - 44, 12, 6, C(0x22384f), (COLORREF)-1, 0);
        if (pct > 0) rrect(dc, s, 22, y0 + 54, (pw - 44) * pct / 100.0f, 12, 6, gold, (COLORREF)-1, 0);
        txt(dc, s, f_msg, tx, 22, y0 + 76, pw - 44, 24, DT_LEFT | DT_SINGLELINE, msg);
    } else {
        for (int k = 0; k < n; k++) {
            int i = col[k];
            float rx = 22 + k * 212, ry = y0 + 54;
            int ok = s_res[i] >= s_age.need[i];
            txt(dc, s, f_lab, C(rc[i]), rx, ry, 190, 26, DT_LEFT | DT_SINGLELINE, rn[i]);
            _snwprintf(b, 48, L"%d / %d", s_res[i], s_age.need[i]);
            txt(dc, s, f_val, ok ? tx : C(0xffffff), rx, ry, 190, 26, DT_RIGHT | DT_SINGLELINE, b);
            float p = s_age.need[i] ? (float)s_res[i] / s_age.need[i] : 1;
            if (p > 1) p = 1;
            if (p < 0) p = 0;
            rrect(dc, s, rx, ry + 30, 190, 6, 3, C(0x22384f), (COLORREF)-1, 0);
            if (p > 0) rrect(dc, s, rx, ry + 30, 190 * p, 6, 3, ok ? green : C(rc[i]), (COLORREF)-1, 0);
        }
        txt(dc, s, f_msg, s_age.ready ? gold : dim, 22, y0 + PH - 32, pw - 44, 24, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, msg);
    }
    GdiFlush();
    DWORD *out = malloc((size_t)w * h * 4);
    if (out) {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int r = 0, g = 0, bb = 0, k = 0;
                for (int j = 0; j < 2; j++)
                    for (int i = 0; i < 2; i++) {
                        DWORD v = px[(y * 2 + j) * W2 + x * 2 + i] & 0xffffff;
                        if (v == KEY) continue;
                        r += v >> 16 & 255; g += v >> 8 & 255; bb += v & 255; k++;
                    }
                out[y * w + x] = k ? (DWORD)(k * 240 / 4) << 24 | (DWORD)gamma_inverse(0, r / k) << 16 |
                                     (DWORD)gamma_inverse(1, g / k) << 8 | (DWORD)gamma_inverse(2, bb / k) : 0;
            }
        upload_bgra(out, w, h, &s_ttex, &s_tsrv, &s_ttw, &s_tth);
        free(out);
    }
    SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc);
fonts:
    DeleteObject(f_head); DeleteObject(f_name); DeleteObject(f_lab); DeleteObject(f_val); DeleteObject(f_msg);
}

/* 3.9.9: pointing at a resource number: what comes in per minute of game time (the game's own "gathered"
   statistic for it, player +0x4a8 keys 7 food, 8 wood, 10 stone, 9 gold, 11 iron), and the last five minutes */
static const int RES_KEY[5] = { 7, 8, 10, 9, 11 };
static struct { double t; int v[5]; } s_gs[64];           /* a sample every 5 s of game time: 5 minutes */
static int s_gn, s_gh;
static double s_g_last = -1;
static void gather_sample(BYTE *pl, double ms)
{
    if (ms < s_g_last) { s_gn = 0; s_gh = 0; }              /* another match */
    if (s_g_last >= 0 && ms - s_g_last < 5000.0 && ms >= s_g_last) return;
    s_g_last = ms;
    if (!readable(pl + EE_STATS_OFS, 0x300)) return;
    s_gs[s_gh].t = ms;
    for (int r = 0; r < 5; r++) s_gs[s_gh].v[r] = stat_of(pl + EE_STATS_OFS, RES_KEY[r]);
    s_gh = (s_gh + 1) % 64;
    if (s_gn < 64) s_gn++;
}
static int gathered_since(int r, double ms_ago, double now_ms, double *span)   /* -1: no sample that old */
{
    int cur = (s_gh + 63) % 64, best = -1;
    for (int i = 0; i < s_gn; i++) {
        int k = (s_gh + 63 - i) % 64;
        if (now_ms - s_gs[k].t >= ms_ago - 2500.0) { best = k; break; }
    }
    if (best < 0 || !s_gn) return -1;
    *span = s_gs[cur].t - s_gs[best].t;
    return s_gs[cur].v[r] - s_gs[best].v[r];
}
static ID3D11Texture2D *s_rtex;
static ID3D11ShaderResourceView *s_rsrv;
static int s_rtw, s_rth;
static unsigned s_rhash;
static int s_rt_res, s_rt_rate, s_rt_bar[5];
static void make_res_tip(float f)
{
    static const wchar_t *rn[5] = { L"FOOD", L"WOOD", L"STONE", L"GOLD", L"IRON" };
    static const DWORD rc[5] = { 0xe8a25a, 0xc8a070, 0xb0b4bc, 0xf0c95a, 0x8fa3b8 };
    int r = s_rt_res;
    float s = f * 2, PW = 380, PH = 150, AR = 10;
    int w = (int)(PW * f + 0.5f) & ~1, h = (int)((PH + AR) * f + 0.5f), W2 = w * 2, H2 = h * 2;
    DWORD *px; HBITMAP bm; HGDIOBJ ob;
    HDC dc = dib(W2, H2, &px, &bm, &ob);
    if (!dc) return;
    for (int i = 0; i < W2 * H2; i++) px[i] = KEY;
    HFONT f_head = mkfont(20 * s, 1), f_rate = mkfont(22 * s, 1), f_lab = mkfont(17 * s, 0), f_sm = mkfont(14 * s, 0);
    const COLORREF cyan = C(0x5dc8d2), tx = C(0xe2e8f2), dim = C(0x9aaac0), green = C(0x7cf0a0);
    rrect(dc, s, 0, 0, PW, PH, 8, C(0x0a1424), cyan, (int)(2 * s));
    {
        HBRUSH br = CreateSolidBrush(cyan);
        HGDIOBJ obr = SelectObject(dc, br), op = SelectObject(dc, GetStockObject(NULL_PEN));
        POINT pt[3] = { { (LONG)((60 - AR) * s), (LONG)(PH * s - 2 * s) }, { (LONG)((60 + AR) * s), (LONG)(PH * s - 2 * s) }, { (LONG)(60 * s), (LONG)((PH + AR) * s) } };
        Polygon(dc, pt, 3);
        SelectObject(dc, obr); SelectObject(dc, op); DeleteObject(br);
    }
    wchar_t b[64];
    txt(dc, s, f_head, C(rc[r]), 20, 14, 200, 28, DT_LEFT | DT_SINGLELINE, rn[r]);
    if (s_rt_rate >= 0) _snwprintf(b, 64, L"+ %d / min", s_rt_rate); else wcscpy(b, L"measuring...");
    txt(dc, s, f_rate, s_rt_rate > 0 ? green : dim, 20, 12, PW - 40, 30, DT_RIGHT | DT_SINGLELINE, b);
    txt(dc, s, f_lab, tx, 20, 50, PW - 40, 24, DT_LEFT | DT_SINGLELINE, L"Gathered per minute of game time");
    int mx = 1;
    for (int i = 0; i < 5; i++) if (s_rt_bar[i] > mx) mx = s_rt_bar[i];
    for (int i = 0; i < 5; i++) {
        if (s_rt_bar[i] < 0) continue;
        float bh = 44.0f * s_rt_bar[i] / mx;
        if (bh < 2) bh = 2;
        COLORREF bc = C(rc[r]);
        if (i < 4) bc = RGB(GetRValue(bc) / 2 + 10, GetGValue(bc) / 2 + 20, GetBValue(bc) / 2 + 36);
        rrect(dc, s, 20 + i * 30, 132 - bh, 22, bh, 2, bc, (COLORREF)-1, 0);
    }
    txt(dc, s, f_sm, dim, 180, 92, PW - 200, 20, DT_LEFT | DT_SINGLELINE, L"the last five minutes,");
    txt(dc, s, f_sm, dim, 180, 110, PW - 200, 20, DT_LEFT | DT_SINGLELINE, L"one bar a minute");
    GdiFlush();
    DWORD *out = malloc((size_t)w * h * 4);
    if (out) {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int rr = 0, g = 0, bb = 0, k = 0;
                for (int j = 0; j < 2; j++)
                    for (int i = 0; i < 2; i++) {
                        DWORD v = px[(y * 2 + j) * W2 + x * 2 + i] & 0xffffff;
                        if (v == KEY) continue;
                        rr += v >> 16 & 255; g += v >> 8 & 255; bb += v & 255; k++;
                    }
                out[y * w + x] = k ? (DWORD)(k * 240 / 4) << 24 | (DWORD)gamma_inverse(0, rr / k) << 16 |
                                     (DWORD)gamma_inverse(1, g / k) << 8 | (DWORD)gamma_inverse(2, bb / k) : 0;
            }
        upload_bgra(out, w, h, &s_rtex, &s_rsrv, &s_rtw, &s_rth);
        free(out);
    }
    SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc);
    DeleteObject(f_head); DeleteObject(f_rate); DeleteObject(f_lab); DeleteObject(f_sm);
}
static void res_tip_draw(int W, int H, float k)
{
    int me = *(int *)EE_ME;
    BYTE *pl = me >= 0 && me < 16 && readable((void *)(EE_PLAYERS + 4 * me), 4) ? *(BYTE **)(EE_PLAYERS + 4 * me) : NULL;
    if (!pl || !readable(pl, 0xb10)) return;
    gather_sample(pl, s_st.ms);
    if (ee_now() - s_res_t > 2000.0 || s_res_y < 0) return;
    float f = H / 1440.0f * k;
    if (f < 0.5f) f = 0.5f;
    int hov = -1;
    for (int r = 0; r < 5; r++) {                          /* the icon left of the number, the number's box */
        int x0 = s_res_x[r] - (int)(52 * f), x1 = s_res_x[r] + (int)(112 * f);
        if (g_cursor_x >= x0 && g_cursor_x < x1 && g_cursor_y >= s_res_y - (int)(10 * f) && g_cursor_y < s_res_y + (int)(34 * f)) hov = r;
    }
    static int test = -1;
    if (test < 0) { char ini[MAX_PATH]; snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir); test = GetPrivateProfileIntA("Debug", "ResTipTest", 0, ini); }
    if (test >= 1 && test <= 5) hov = test - 1;
    if (hov < 0) return;
    double span = 0;
    int got = gathered_since(hov, 60000.0, s_st.ms, &span);
    s_rt_res = hov;
    s_rt_rate = got >= 0 && span > 20000.0 ? (int)(got * 60000.0 / span + 0.5) : -1;
    for (int i = 0; i < 5; i++) {                           /* minute bars, oldest first */
        double s1 = 0, s2 = 0;
        int a = gathered_since(hov, (5 - i) * 60000.0, s_st.ms, &s1), bq = gathered_since(hov, (4 - i) * 60000.0, s_st.ms, &s2);
        s_rt_bar[i] = a >= 0 && (bq >= 0 || i == 4) && s1 > 0 ? a - (i == 4 ? 0 : bq) : -1;
    }
    unsigned hs = 2166136261u;
#define MX2(v) hs = (hs ^ (unsigned)(v)) * 16777619u
    MX2(hov); MX2(s_rt_rate); for (int i = 0; i < 5; i++) MX2(s_rt_bar[i]); MX2((int)(f * 1000)); MX2(gamma_inverse(1, 200));
#undef MX2
    if (!s_rtex || hs != s_rhash) { make_res_tip(f); s_rhash = hs; }
    if (!s_rsrv) return;
    int x0 = s_res_x[hov] - (int)(70 * f), y0 = s_res_y - (int)(14 * f) - s_rth;
    if (x0 < 4) x0 = 4;
    if (x0 + s_rtw > W - 4) x0 = W - 4 - s_rtw;
    RECT d = { x0, y0, x0 + s_rtw, y0 + s_rth };
    quad_draw(s_rsrv, &d, NULL, s_rtw, s_rth, 4, W, H, NULL);
}

void mi_topbar_release(void)
{
    SAFE_RELEASE(s_csrv); SAFE_RELEASE(s_ctex); s_ctw = s_cth = 0; s_chash = 0;
    SAFE_RELEASE(s_tsrv); SAFE_RELEASE(s_ttex); s_ttw = s_tth = 0; s_thash = 0;
    SAFE_RELEASE(s_rsrv); SAFE_RELEASE(s_rtex); s_rtw = s_rth = 0; s_rhash = 0;
}

/* text.c: the DC session that drew the age name has just put its text on the picture */

void mi_topbar_draw(void)
{
    if (!s_in_match || !topbar_on() || !check_build() || s_top_frame == G.frames + 1) return;
    s_top_frame = G.frames + 1;
    read_state();
    if (!s_st.ok) return;
    int W = G.rt_w, H = G.rt_h;
    float k = hud_size(), bar = 0.0292f * k * H;
    /* the left bookend and the title plate, as build_mod.py places them (dbuiback, scale_hud) */
    float bx0 = (0.5f + (0.3017f - 0.5f) * k) * W, bx1 = (0.5f + (0.3594f - 0.5f) * k) * W, px1 = (0.5f + (0.6411f - 0.5f) * k) * W;
    ID3D11RenderTargetView *rtv = active_rtv();
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &rtv, NULL);
    long sec = (long)(s_st.ms / 1000.0);
    wchar_t t[24];
    if (sec >= 3600) _snwprintf(t, 24, L"%ld:%02ld:%02ld", sec / 3600, sec / 60 % 60, sec % 60);
    else _snwprintf(t, 24, L"%02ld:%02ld", sec / 60, sec % 60);
    unsigned h = 2166136261u;
    for (const wchar_t *c = t; *c; c++) h = (h ^ *c) * 16777619u;
    h = (h ^ (unsigned)(bar * 100)) * 16777619u;
    h = (h ^ (unsigned)gamma_inverse(1, 200)) * 16777619u;
    if (!s_ctex || h != s_chash) { make_clock(t, bar, bx1 - bx0); s_chash = h; }
    int mid = s_title.bottom > s_title.top ? (s_title.top + s_title.bottom) / 2 : (int)(bar * 0.45f);
    if (s_csrv) {
        int x0 = (int)((bx0 + bx1) / 2 - s_ctw / 2.0f), y0 = mid - s_cth / 2;
        RECT d = { x0, y0, x0 + s_ctw, y0 + s_cth };
        quad_draw(s_csrv, &d, NULL, s_ctw, s_cth, 4, W, H, NULL);
    }
    int test = 0;
    {   /* [Debug] TopBarTipTest=1 keeps the tooltip open (screenshots) */
        static int v = -1;
        if (v < 0) { char ini[MAX_PATH]; snprintf(ini, sizeof ini, "%s\\ee2k_renderer.ini", g_dir); v = GetPrivateProfileIntA("Debug", "TopBarTipTest", 0, ini); }
        test = v;
    }
    int hov = test || (g_cursor_x >= bx1 && g_cursor_x < px1 && g_cursor_y >= 0 && g_cursor_y < bar);
    if (hov && s_age.next && s_res[0] >= 0) {
        float f = H / 1440.0f * k;
        if (f < 0.5f) f = 0.5f;
        unsigned th = 2166136261u;
#define MX(v) th = (th ^ (unsigned)(v)) * 16777619u
        MX(s_age.next); MX(s_age.busy); MX(s_age.ready); for (int r = 0; r < 5; r++) { MX(s_res[r]); MX(s_age.need[r]); }
        MX(s_age.pct); MX(s_age.left_ms / 1000); MX((int)(f * 1000)); MX(gamma_inverse(1, 200));
#undef MX
        if (!s_ttex || th != s_thash) { make_tip(f); s_thash = th; }
        int cx = s_title.right > s_title.left ? (s_title.left + s_title.right) / 2 : (int)((bx1 + px1) / 2);
        if (s_title.right > s_title.left) {                    /* the age name underlined in gold */
            float gold[4] = { 0xf0 / 255.0f, 0xc1 / 255.0f, 0x6a / 255.0f, 0.85f };
            int lw = f >= 0.75f ? 2 : 1;
            RECT u = { s_title.left, s_title.bottom - lw, s_title.right, s_title.bottom };
            if (u.bottom > (LONG)bar - 3 * lw) OffsetRect(&u, 0, (LONG)bar - 3 * lw - u.bottom);
            quad_draw(NULL, &u, NULL, 1, 1, 4, W, H, gold);
        }
        if (s_tsrv) {
            int x0 = cx - s_ttw / 2, y0 = (int)(bar - 2 * f);
            if (x0 < 4) x0 = 4;
            if (x0 + s_ttw > W - 4) x0 = W - 4 - s_ttw;
            RECT d = { x0, y0, x0 + s_ttw, y0 + s_tth };
            quad_draw(s_tsrv, &d, NULL, s_ttw, s_tth, 4, W, H, NULL);
        }
    }
    res_tip_draw(W, H, k);                                  /* 3.9.9 */
    device_invalidate_rt();
}
